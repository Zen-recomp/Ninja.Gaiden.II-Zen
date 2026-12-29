// ng2 - ReXGlue Recompiled Project

#ifdef __APPLE__
#include <libproc.h>
#include <sys/mman.h>
#include <unistd.h>
#include <cstdio>
#include <vector>
#endif
#include <rex/app/title_app.h>

#include <rex/kernel/heap.h>
#include <rex/ui/ui_system.h>

#ifdef NG2_METAL
#include <unistd.h>
#endif

#include <cstdio>
#include <cstdlib>
#include <string>

#include "generated/default/ng2_init.h"
#include "live.h"
#include "menu_ui.h"
#include "script_pad.h"
#include "settings.h"

extern rex::kernel::GuestAddressSpace* g_ng2_space;  // ng2_hooks.cpp

#ifdef __APPLE__
// The console's memory is a shared memory object of 4.5 GB address space, and such an object outlives the program
// until the Mac restarts unless its name is removed. Removed here, right after it was mapped, macOS frees it with
// the process, also after a crash or a forced quit.
static void ForgetSharedMemoryName() {
  const int pid = getpid();
  std::vector<proc_fdinfo> files(1024);
  const int bytes = proc_pidinfo(pid, PROC_PIDLISTFDS, 0, files.data(), int(files.size() * sizeof(proc_fdinfo)));
  for (int i = 0; i < bytes / int(sizeof(proc_fdinfo)); ++i) {
    if (files[i].proc_fdtype != PROX_FDTYPE_PSHM) continue;
    pshm_fdinfo info{};
    if (proc_pidfdinfo(pid, files[i].proc_fd, PROC_PIDFDPSHMINFO, &info, sizeof info) < int(sizeof info)) continue;
    if (info.pshminfo.pshm_stat.vst_size < (int64_t(1) << 32)) continue;  // small ones belong to the system
    if (shm_unlink(info.pshminfo.pshm_name) != 0) std::perror("NG2: shared memory name");
  }
}
#endif

class Ng2App : public rex::app::TitleApp {
 public:
  Ng2App() : TitleApp("ng2", kPPCImageConfig) {
#ifdef NG2_METAL
    // Apple's performance overlay can only be shown if it was asked for before Metal starts. Live::ShowPerformance
    // hides it until the player wants it.
    if (!std::getenv("NG2_NO_OVERLAY")) setenv("MTL_HUD_ENABLED", "1", 1);
#endif
  }

 protected:
  void OnRegisterModules(std::vector<rex::IModule*>& modules) override {
    TitleApp::OnRegisterModules(modules);
    modules.push_back(&script_pad_);
  }

  rex::Result<void> OnTitleLaunch(rex::kernel::TitleRuntime& title) override {
    started_ = true;
    ng2::UsePlayOptions(ng2::LoadSettings(ng2::SettingsPath()).play);
    ng2::StartMenu(GetUI(), GetInput());
    g_ng2_space = &static_cast<rex::kernel::GuestAddressSpace&>(title.GetGuestHeap());
#ifdef __APPLE__
    ForgetSharedMemoryName();
#endif
#ifdef NG2_METAL
    ng2::gfx::StopLive(false);  // the title was restarted
    void* layer = nullptr;
    if (GetUI().HasWindow()) {
      if (auto window = GetUI().GetNativeWindow()) layer = window->layer;
    }
    const char* home = std::getenv("HOME");
    std::string cache = home ? std::string(home) + "/Library/Caches/ng2" : "";
    if (const char* folder = std::getenv("NG2_CACHE"); folder && *folder) cache = folder;
    auto& space = static_cast<rex::kernel::GuestAddressSpace&>(title.GetGuestHeap());
    if (!ng2::gfx::StartLive(space, layer, 1280, 720, cache))
      std::fprintf(stderr, "NG2: the native renderer is off\n");
#endif
    return TitleApp::OnTitleLaunch(title);
  }
  // Shutdown unloads the title, and frees its memory, before it calls OnShutdown.
  void OnRun() override {
    const bool played = started_ && !rex::app::IsShutdownRequested();
    TitleApp::OnRun();
    ng2::StopMenu();
#ifdef NG2_METAL
    ng2::gfx::StopLive(true);
    // The runtime now stops the game's threads by throwing rex::ThreadStop through them. Its Mac
    // libraries each have a private copy of that type, so one thrown in librexxam is never caught in
    // librexkernel and ends the process with a crash report. Nothing but the log is written after this
    // point, so leave here. A recording for PGO is written by a normal exit.
    if (played && !std::getenv("LLVM_PROFILE_FILE")) {
      std::fflush(nullptr);
      _exit(0);
    }
#endif
  }
  void OnShutdown() override {
    ng2::StopMenu();
#ifdef NG2_METAL
    ng2::gfx::StopLive(false);
#endif
    TitleApp::OnShutdown();
  }

 private:
  bool started_ = false;
  ng2::ScriptPadProvider script_pad_;
};

REX_TITLE_APP(Ng2App)
