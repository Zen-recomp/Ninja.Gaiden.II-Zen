# Licences

The code of this project is under the MIT licence ([`LICENSE`](../LICENSE), Copyright (c) 2026 Zen Recomp).

**In this repository**

| Part | Licence |
|---|---|
| Direct3D hooks, console state reading and function names (`ng2/src/gfx_hooks.cpp`, `guest_state.*`), after [pgr4-native](https://github.com/shaunsingh/pgr4-native) | [MIT](pgr4-native-MIT.txt) |
| Parts of the Metal renderer (`render/metal/core`: `pipeline_state.*`, `primitive_conv.*`, `texture_layout.*`, `xenos_defs.h`; `render/metal/metal_resolve.mm`) and the shader instruction format (`render/shader/decode.h`), after the [Xenia project](https://github.com/xenia-project/xenia) and the ReXGlue SDK | [BSD 3-Clause](ReXGlue-SDK-BSD-3-Clause.txt) |
| Parts of the same renderer files, and `rt_tracker.*`, `frame_pacer.h` and `graphics_settings.h` in `render/metal/core`, after [pgr4-native](https://github.com/shaunsingh/pgr4-native) | [MIT](pgr4-native-MIT.txt) |
| Memory reservations (`ng2/src/rex_resv.h`), modelled on the [Xenia project](https://github.com/xenia-project/xenia) | [BSD 3-Clause](ReXGlue-SDK-BSD-3-Clause.txt) |
| Fixes for the command ring and thread start in `ng2/config`, and the Chapter 12 effect check and the place of the cutscene marks in `ng2/src/ng2_hooks.cpp`, after [IzunaRecomp](https://github.com/YaibaKamikaze/IzunaRecomp) | [MIT](IzunaRecomp-MIT.txt) |

**Downloaded by `mac/setup.sh`:** the [ReXGlue SDK](https://github.com/rexglue/rexglue-sdk) 0.12.0. Its libraries go into the app you build:

| Part | Licence |
|---|---|
| ReXGlue SDK, with parts of the Xenia project | [BSD 3-Clause](ReXGlue-SDK-BSD-3-Clause.txt) |
| [Dear ImGui](https://github.com/ocornut/imgui) and its built-in font | [MIT](Dear-ImGui-MIT.txt), [MIT](ProggyFonts-MIT.txt) |
| [SDL 3](https://github.com/libsdl-org/SDL) | [zlib](SDL3-zlib.txt) |
| [MoltenVK](https://github.com/KhronosGroup/MoltenVK) | [Apache 2.0](MoltenVK-Apache-2.0.txt) |

The SDK brings smaller libraries too. The app you build carries all their texts in `Contents/Resources/licences/ReXGlue`.
The SDK's `rexglue` program contains a part of GNU binutils and is under the GPL 2.0 or later. It only runs during the
build and is not part of the app; its source is the SDK's repository at the tag `v0.12.0`.

The in-game menu uses fonts that come with macOS. No font file is in this repository.
