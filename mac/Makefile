# Build with Apple's command line tools alone.  usage: make -f mac/Makefile -j4   (run mac/setup.sh first: it links the disc and the SDK)
ROOT := $(abspath $(dir $(abspath $(lastword $(MAKEFILE_LIST))))/..)
OUT  ?= mac
SDK  ?= $(ROOT)/tools/rexglue-mac/mac-arm64
G    := $(ROOT)/ng2/generated/default
O    := $(ROOT)/ng2/out/$(OUT)
BIN  := $(O)/Release
OPT  ?= -O3
# Independent load-checkup switches (set to 0 to A/B benchmark against baseline):
#   NG2_MCPU=0             -> generic -march=armv8-a instead of -mcpu=apple-m1
#   NG2_OPT_STACK=0        -> keep volatile on REX_STACK_LOAD_U* / REX_STACK_STORE_U*
#   NG2_OPT_FLUSH=0        -> keep dead ctx.fpscr flush-mode checks and msr fpcr writes
#   NG2_OPT_PHYS_BASE=0    -> compute REX_PHYS_HOST_OFFSET on (reg + imm) per access
#   NG2_OPT_DIRECT_CALLS=0 -> keep weak,noinline thunks on unhooked functions
#   NG2_LTO=0              -> disable ThinLTO cross-TU inlining
NG2_MCPU             ?= 1
NG2_OPT_STACK        ?= 1
NG2_OPT_FLUSH        ?= 1
NG2_OPT_PHYS_BASE    ?= 1
NG2_OPT_DIRECT_CALLS ?= 1
NG2_LTO              ?= 1
CPU_FLAG := $(if $(filter 0,$(NG2_MCPU)),-march=armv8-a,-mcpu=apple-m1)
OPT_DEFS := -DNG2_OPT_STACK=$(NG2_OPT_STACK) -DNG2_OPT_FLUSH=$(NG2_OPT_FLUSH) \
            -DNG2_OPT_PHYS_BASE=$(NG2_OPT_PHYS_BASE) -DNG2_OPT_DIRECT_CALLS=$(NG2_OPT_DIRECT_CALLS)
# PGO=generate builds a game that records which code is hot while it runs; PGO=<file> uses the recording.
PGO  ?=
ifeq ($(PGO),generate)
PROF := -fprofile-instr-generate
LTO_FLAG :=
LTO_LINK :=
else
ifneq ($(PGO),)
PROF := -fprofile-instr-use=$(abspath $(PGO)) -Wno-profile-instr-unprofiled -Wno-profile-instr-out-of-date -Wno-backend-plugin
endif
LTO_FLAG := $(if $(filter 0,$(NG2_LTO)),,-flto=thin)
LTO_LINK := $(if $(filter 0,$(NG2_LTO)),,-flto=thin -Wl,-cache_path_lto,$(O)/lto-cache)
endif
BASE := -arch arm64 $(CPU_FLAG) -mmacosx-version-min=14.0 $(OPT) -DNDEBUG $(OPT_DEFS) $(PROF)
CXXF := $(BASE) -std=gnu++23 -fexperimental-library -DREX_PHYSICAL_OFFSET_IN_CODE=1 \
  '-DIMGUI_USER_CONFIG="rex/ui/imgui_config.h"' '-DREXGLUE_BUILD_CONFIG="Release"' -isystem $(SDK)/include \
  -DNG2_METAL=1 -I$(ROOT)/ng2 -I$(ROOT)/ng2/src -I$(G)
GENF := $(CXXF) -g0 -fasynchronous-unwind-tables -w
# Startup registration runs once at launch: keep it out of PGO and LTO so it builds in ~1s.
REGF := -arch arm64 $(CPU_FLAG) -mmacosx-version-min=14.0 -O1 -DNDEBUG $(OPT_DEFS) \
  -std=gnu++23 -fexperimental-library -DREX_PHYSICAL_OFFSET_IN_CODE=1 \
  '-DIMGUI_USER_CONFIG="rex/ui/imgui_config.h"' '-DREXGLUE_BUILD_CONFIG="Release"' -isystem $(SDK)/include \
  -DNG2_METAL=1 -I$(ROOT)/ng2 -I$(ROOT)/ng2/src -I$(G) -g0 -w

GEN  := $(patsubst $(G)/%.cpp,$(O)/gen/%.o,$(wildcard $(G)/*.cpp))
HOST := $(patsubst %,$(O)/host/%.o,main ng2_hooks gfx_hooks guest_state live settings hud menu menu_ui overlay_convert)
RND  := $(patsubst %,$(O)/render/%.o,shader/translate metal/metal_textures metal/metal_resolve metal/metal_pipelines metal/metal_overlay metal/metal_frame_gen metal/metal_backend \
  metal/core/texture_layout metal/core/primitive_conv metal/core/pipeline_state metal/core/rt_tracker metal/core/hd_hash metal/core/hd_pack)
DEP  := $(GEN:.o=.d) $(HOST:.o=.d) $(RND:.o=.d)
LIBS := rexbase rexppc rexkernel rexxam rexxbdm rexapp
RUN  := $(LIBS) rexfilesystem rexapu rexhid rexui rexgpu rexgpu-xenos-null rexgpu-xenos-vulkan rexapu-sdl3 rexhid-sdl3 rexui-sdl3

.PHONY: all codegen
all: $(BIN)/ng2
	@for l in $(RUN); do cp -c -f $(SDK)/lib/lib$$l.dylib $(BIN)/ 2>/dev/null || cp -f $(SDK)/lib/lib$$l.dylib $(BIN)/; done
	@cp -f $(SDK)/lib/libSDL3.0.dylib $(BIN)/
	@mkdir -p $(BIN)/vulkan/lib $(BIN)/vulkan/share/vulkan/icd.d
	@cp -f $(SDK)/lib/libMoltenVK.dylib $(BIN)/vulkan/lib/ && cp -f $(SDK)/share/vulkan/icd.d/MoltenVK_icd.json $(BIN)/vulkan/share/vulkan/icd.d/
	@echo built $(BIN)/ng2

codegen:
	cd $(ROOT)/ng2 && $(SDK)/bin/rexglue codegen ng2_manifest.toml
	python3 -I $(ROOT)/tools/patch_codegen_opt.py $(ROOT)/ng2/generated
	python3 -I $(ROOT)/tools/patch_reservations.py $(ROOT)/ng2/generated $(ROOT)/ng2/src/rex_resv.h

$(O)/pch.pch: $(G)/ng2_pch.h $(ROOT)/ng2/src/rex_resv.h
	@mkdir -p $(O)/gen $(O)/host $(O)/lto-cache $(BIN)
	clang++ $(GENF) $(LTO_FLAG) -x c++-header $< -o $@
$(O)/gen/ng2_register.o $(O)/gen/ng2_init.o: $(O)/gen/%.o: $(G)/%.cpp
	@mkdir -p $(O)/gen
	@clang++ $(REGF) -MMD -MP -c $< -o $@ && echo $*
$(O)/gen/%.o: $(G)/%.cpp $(O)/pch.pch
	@clang++ $(GENF) $(LTO_FLAG) -include-pch $(O)/pch.pch -MMD -MP -c $< -o $@ && echo $*
$(O)/host/%.o: $(ROOT)/ng2/src/%.cpp $(O)/pch.pch
	clang++ $(CXXF) $(LTO_FLAG) -MMD -MP -c $< -o $@
$(O)/host/alloc.o: $(SDK)/lib/cmake/rexglue/rexglue_host_alloc_stub.cpp $(O)/pch.pch
	clang++ $(CXXF) -c $< -o $@
$(O)/render/%.o: $(ROOT)/render/%.cpp
	@mkdir -p $(dir $@)
	clang++ $(BASE) $(LTO_FLAG) -std=c++20 -I$(ROOT)/render -I$(ROOT)/render/metal -MMD -MP -c $< -o $@
$(O)/render/%.o: $(ROOT)/render/%.mm
	@mkdir -p $(dir $@)
	clang++ $(BASE) -std=c++20 -fobjc-arc -I$(ROOT)/render -I$(ROOT)/render/metal -MMD -MP -c $< -o $@
$(BIN)/ng2: $(GEN) $(HOST) $(O)/host/alloc.o $(RND)
	@mkdir -p $(O)/lto-cache $(BIN)
	clang++ $(BASE) $(LTO_LINK) $^ -L$(SDK)/lib $(LIBS:%=-l%) $(SDK)/lib/librexxenos.a -framework Metal -framework MetalFX -framework QuartzCore -framework Foundation -Wl,-rpath,@executable_path -o $@

-include $(DEP)
