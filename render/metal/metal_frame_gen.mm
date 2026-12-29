#include "metal_frame_gen.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>

#if __has_include(<MetalFX/MTLFXFrameInterpolator.h>)
#import <MetalFX/MetalFX.h>
#define NG2_FRAME_GEN 1
#endif

namespace ng2::metal {

#ifdef NG2_FRAME_GEN

namespace {
constexpr uint32_t kLines[] = {540, 720, 900, 1080, 1440, 1800, 2160};
constexpr uint32_t kFirstLines = 720, kSteady = 240;  // made pictures in a row before a larger size is tried
constexpr uint32_t kForget = 3600;                    // and before one that was too much is tried again
constexpr float kRoomMs = 5;                          // what a picture may cost

id<MTLTexture> Make(id<MTLDevice> device, MTLPixelFormat format, uint32_t w, uint32_t h, MTLTextureUsage usage) {
  MTLTextureDescriptor* d = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:format width:w height:h mipmapped:NO];
  d.storageMode = MTLStorageModePrivate;
  d.usage = usage;
  return [device newTextureWithDescriptor:d];
}

// Tests: NG2_FRAME_GEN_DUMP=<folder>; every 97th made picture and its two neighbours go there as raw BGRA.
void Dump(id<MTLCommandBuffer> cb, NSArray<id<MTLTexture>>* pictures) {
  static const char* folder = std::getenv("NG2_FRAME_GEN_DUMP");
  static int made = 0;
  if (!folder || !*folder || ++made % 97) return;
  const NSUInteger w = pictures[0].width, h = pictures[0].height, row = (w * 4 + 255) & ~NSUInteger(255);
  id<MTLBlitCommandEncoder> blit = [cb blitCommandEncoder];
  for (NSUInteger i = 0; i < pictures.count; ++i) {
    id<MTLBuffer> to = [cb.device newBufferWithLength:row * h options:MTLResourceStorageModeShared];
    [blit copyFromTexture:pictures[i] sourceSlice:0 sourceLevel:0 sourceOrigin:MTLOriginMake(0, 0, 0) sourceSize:MTLSizeMake(w, h, 1)
                 toBuffer:to destinationOffset:0 destinationBytesPerRow:row destinationBytesPerImage:row * h];
    NSString* name = [NSString stringWithFormat:@"%s/%03d-%lu-%lux%lu.bgra", folder, made / 97, i, row / 4, h];
    [cb addCompletedHandler:^(id<MTLCommandBuffer>) {
      [[NSData dataWithBytes:to.contents length:row * h] writeToFile:name atomically:YES];
    }];
  }
  [blit endEncoding];
}
}  // namespace

bool FrameGenerator::Supported(id<MTLDevice> device) {
  if (@available(macOS 26.0, *)) return [MTLFXFrameInterpolatorDescriptor supportsDevice:device];
  return false;
}

bool FrameGenerator::Build(id<MTLDevice> device, uint32_t w, uint32_t h) {
  effect_ = nil, depth_ = motion_ = nil;
  for (int i = 0; i < 2; ++i) picture_[i] = out_[i] = nil;
  have_previous_ = cleared_ = false, reset_ = true, in_a_row_ = 0;
  cost_ms_ = std::make_shared<std::atomic<float>>(0.0f);
  width_ = w, height_ = h;
  if (@available(macOS 26.0, *)) {
    if (!Supported(device)) return false;
    MTLFXFrameInterpolatorDescriptor* d = [MTLFXFrameInterpolatorDescriptor new];
    d.colorTextureFormat = d.outputTextureFormat = MTLPixelFormatBGRA8Unorm;
    d.depthTextureFormat = MTLPixelFormatDepth32Float;
    d.motionTextureFormat = MTLPixelFormatRG16Float;
    d.inputWidth = d.outputWidth = w;
    d.inputHeight = d.outputHeight = h;
    id<MTLFXFrameInterpolator> fx = [d newFrameInterpolatorWithDevice:device];
    if (!fx) return false;
    const MTLTextureUsage both = MTLTextureUsageShaderRead | MTLTextureUsageRenderTarget;
    for (int i = 0; i < 2; ++i) {
      picture_[i] = Make(device, MTLPixelFormatBGRA8Unorm, w, h, fx.colorTextureUsage | both);
      out_[i] = Make(device, MTLPixelFormatBGRA8Unorm, w, h, fx.outputTextureUsage | both);
    }
    depth_ = Make(device, MTLPixelFormatDepth32Float, w, h, fx.depthTextureUsage | both);
    motion_ = Make(device, MTLPixelFormatRG16Float, w, h, fx.motionTextureUsage | both);
    if (!picture_[0] || !picture_[1] || !out_[0] || !out_[1] || !depth_ || !motion_) return false;
    effect_ = fx;
    std::fprintf(stderr, "ng2-metal: pictures between the frames: on, %ux%u\n", w, h);
    return true;
  }
  return false;
}

id<MTLTexture> FrameGenerator::Target(id<MTLDevice> device, uint32_t w, uint32_t h) {
  if (w != frame_width_ || h != frame_height_) {
    frame_width_ = w, frame_height_ = h;
    lines_ = std::min(kFirstLines, h), most_lines_ = h;
  } else if (in_a_row_ && in_a_row_ % kSteady == 0 && lines_ < h) {
    if (in_a_row_ >= kForget) most_lines_ = h;
    uint32_t next = h;
    for (uint32_t lines : kLines)
      if (lines > lines_) next = std::min(next, lines);
    const float more = float(next) / float(lines_), cost = cost_ms_->load();
    if (next <= most_lines_ && cost > 0 && cost * more * more < kRoomMs) lines_ = next;
  }
  const uint32_t want_h = lines_ == h ? h : lines_ & ~1u;
  const uint32_t want_w = lines_ == h ? w : uint32_t(uint64_t(w) * lines_ / h) & ~1u;
  if ((want_w != width_ || want_h != height_) && !Build(device, want_w, want_h))
    std::fprintf(stderr, "ng2-metal: pictures between the frames: not possible at %ux%u\n", want_w, want_h);
  return effect_ ? picture_[now_] : nil;
}

void FrameGenerator::Smaller() {
  uint32_t less = lines_;
  for (uint32_t lines : kLines)
    if (lines < lines_) less = lines;
  lines_ = most_lines_ = less;
}

id<MTLTexture> FrameGenerator::Between(id<MTLCommandBuffer> cb, bool make, double seconds) {
  if (!effect_) return nil;
  id<MTLTexture> current = picture_[now_], before = picture_[now_ ^ 1], out = nil;
  if (make && have_previous_) {
    if (@available(macOS 26.0, *)) {
      if (!cleared_) {
        // MetalFX finds the movement in the two pictures itself. It wants these two all the same: no movement, one depth.
        MTLRenderPassDescriptor* p = [MTLRenderPassDescriptor renderPassDescriptor];
        p.colorAttachments[0].texture = motion_;
        p.colorAttachments[0].loadAction = MTLLoadActionClear;
        p.colorAttachments[0].storeAction = MTLStoreActionStore;
        p.colorAttachments[0].clearColor = MTLClearColorMake(0, 0, 0, 0);
        p.depthAttachment.texture = depth_;
        p.depthAttachment.loadAction = MTLLoadActionClear;
        p.depthAttachment.storeAction = MTLStoreActionStore;
        p.depthAttachment.clearDepth = 0.5;
        [[cb renderCommandEncoderWithDescriptor:p] endEncoding];
        cleared_ = true;
      }
      id<MTLFXFrameInterpolator> fx = effect_;
      out = out_[turn_ ^= 1];
      fx.colorTexture = current;
      fx.prevColorTexture = before;
      fx.depthTexture = depth_;
      fx.motionTexture = motion_;
      fx.outputTexture = out;
      fx.motionVectorScaleX = fx.motionVectorScaleY = 0;
      fx.jitterOffsetX = fx.jitterOffsetY = 0;
      fx.nearPlane = 0.1f, fx.farPlane = 1000.0f, fx.fieldOfView = 60.0f;
      fx.aspectRatio = float(width_) / float(height_);
      fx.deltaTime = float(seconds);
      fx.depthReversed = NO;
      fx.shouldResetHistory = reset_ ? YES : NO;
      [fx encodeToCommandBuffer:cb];
      Dump(cb, @[ before, out, current ]);
      std::shared_ptr<std::atomic<float>> cost = cost_ms_;
      [cb addCompletedHandler:^(id<MTLCommandBuffer> done) {
        const float ms = float((done.GPUEndTime - done.GPUStartTime) * 1000), old = cost->load();
        if (ms > 0 && ms < 1000) cost->store(old > 0 ? old + (ms - old) * 0.05f : ms);
      }];
    }
  }
  reset_ = out == nil;
  in_a_row_ = out ? in_a_row_ + 1 : 0;
  have_previous_ = true;
  now_ ^= 1;
  return out;
}

#else  // an SDK before macOS 26

bool FrameGenerator::Supported(id<MTLDevice>) { return false; }
bool FrameGenerator::Build(id<MTLDevice>, uint32_t, uint32_t) { return false; }
void FrameGenerator::Smaller() {}
id<MTLTexture> FrameGenerator::Target(id<MTLDevice>, uint32_t, uint32_t) { return nil; }
id<MTLTexture> FrameGenerator::Between(id<MTLCommandBuffer>, bool, double) { return nil; }

#endif

}  // namespace ng2::metal
