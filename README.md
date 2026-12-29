<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="docs/images/zen-logo-white.png">
    <img src="docs/images/zen-logo.png" alt="Zen Recomp" width="120">
  </picture>
</p>

<h1 align="center">Ninja Gaiden II — Zen Recomp</h1>

<p align="center">
  <strong>Native Apple Silicon static recompilation of <em>Ninja Gaiden II</em> (Xbox 360, 2008) for macOS.</strong>
</p>

<p align="center">
  <img src="https://img.shields.io/badge/release-Beta%202-d61420" alt="Beta 2">
  <img src="https://img.shields.io/badge/platform-macOS%20Apple%20Silicon-black?logo=apple" alt="macOS Apple Silicon">
  <img src="https://img.shields.io/badge/renderer-native%20Metal-blue" alt="Native Metal">
  <img src="https://img.shields.io/badge/license-MIT-green" alt="MIT License">
  <a href="https://buymeacoffee.com/zenrecomp">
    <img src="https://img.shields.io/badge/Buy%20Me%20a%20Coffee-support-FFDD00?logo=buymeacoffee&logoColor=black" alt="Buy Me a Coffee">
  </a>
</p>

<p align="center">
  <a href="https://recomplauncher.com"><picture><source media="(prefers-color-scheme: dark)" srcset="https://recomplauncher.com/assets/press/launcher/badge-light.svg"><img alt="Get it on RecompLauncher" src="https://recomplauncher.com/assets/press/launcher/badge-dark.svg" height="48"></picture></a>
</p>

**Ninja.Gaiden.II-Zen** turns the game's own PowerPC program into native ARM64 code on your Mac: **no emulator, no Rosetta, no Wine, no virtual machine**. A **Metal** renderer made for this game draws it at resolutions from **720p up to 4K**, and a small launcher does the rest.

> [!TIP]
> ## Open the settings menu in the game
> **Keyboard:** press <kbd>M</kbd> &nbsp;&nbsp;·&nbsp;&nbsp; **Controller:** hold <kbd>Back</kbd> and press <kbd>Y</kbd> &nbsp;&nbsp;(<kbd>F1</kbd> works too)
>
> Resolution (**720p, 1080p, 1440p, 4K**), anti-aliasing, texture sharpness, MetalFX, field of view, HUD and a performance overlay are all in there. You see every change at once, while you play. [Which settings suit my Mac?](#the-settings-menu)

<p align="center">
  <img src="docs/images/menu.png" alt="The settings menu in the game" width="720">
</p>

> [!IMPORTANT]
> **This repository contains no game files, no code of the game, no assets and no keys.** You build the port on your own Mac from your own legally obtained copy of *Ninja Gaiden II*. The built app and the generated code must never be shared.

**This port stands on other people's work.** The [ReXGlue SDK](https://github.com/rexglue/rexglue-sdk) translates and runs the game's code, the [Xenia project](https://github.com/xenia-project/xenia) did the Xbox 360 research behind it, and [pgr4-native](https://github.com/shaunsingh/pgr4-native) mapped how Direct3D works inside these games. [IzunaRecomp](https://github.com/YaibaKamikaze/IzunaRecomp) and [openNG2](https://github.com/KamiTK2/openNG2) studied Ninja Gaiden II itself. Our part is the Mac side: the Metal renderer, the in-game menu, the launcher and the installer. [Full credits](#credits)

**This is Beta 2.** Every one of the 14 chapters starts and plays on our M1 MacBook Air. We have not played the game from start to end yet, so you may be the first to see some places. If something looks wrong, please use **Report a problem** in the launcher. Every report helps, thank you!

---

## Table of Contents

- [Features](#features)
- [Quick start](#quick-start)
- [The settings menu](#the-settings-menu)
- [What you need](#what-you-need)
- [Getting your game file](#getting-your-game-file)
- [Controls](#controls)
- [What stays on your Mac](#what-stays-on-your-mac)
- [Updating](#updating)
- [Good to know](#good-to-know)
- [Build it by hand](#build-it-by-hand)
- [Why not CrossOver?](#why-not-crossover)
- [How it works](#how-it-works)
- [Rules for forks and downstream releases](#rules-for-forks-and-downstream-releases)
- [Credits](#credits)
- [License and legal](#license-and-legal)

---

## Features

| Category | What's included |
|---|---|
| **Native Apple Silicon** | The game's program, translated ahead of time to ARM64 with direct calls. |
| **60 frames a second** | The game's own timing, evenly paced. 1440p at 60 on an M1 MacBook Air with 8 GB in the chapters we measured. |
| **120 frames a second** | Experimental, for 120 Hz screens and macOS 26: MetalFX adds a picture between two frames of the game, which keeps its normal speed. Made for the faster chips. |
| **Metal renderer** | 720p to 4K, 2x and 4x anti-aliasing, up to 16x texture filtering, **MetalFX** upscaling. Shaders are cached on disk, and the effects of all 14 chapters are prepared at the start. |
| **Settings menu in the game** | <kbd>M</kbd>, or hold <kbd>Back</kbd> and press <kbd>Y</kbd>. Every change shows at once. |
| **Fits your screen** | The original 16:9 shape, a wider view that fills the screen, or stretched. Field of view from 80% to 130%. |
| **HUD your way** | Health bar and counters from 60% to 140% in size, or hidden. |
| **Performance overlay** | The frame rate and a frame time graph while you play. |
| **Controllers and keyboard** | Xbox, PlayStation and other controllers macOS knows, over USB or Bluetooth, or the keyboard. |
| **Launcher** | Takes your ISO or game folder, suggests graphics for your Mac, changes your keys, backs up your saves, updates the game and makes problem reports. Works with macOS **Game Mode**. |
| **Easy build** | One line in Terminal. Needs only Apple's free Command Line Tools: no Xcode, no Homebrew. |

<p align="center">
  <img src="docs/images/launcher.png" alt="The launcher" width="460">
</p>

---

## Quick start

**You need your own copy of the game** as a disc image (ISO) or as a folder with its files. Not there yet? See [Getting your game file](#getting-your-game-file).

1. Open **Terminal** (`Cmd+Space`, type `Terminal`, press Return), paste this line and press Return:

   ```sh
   curl -fsSL https://raw.githubusercontent.com/Zen-recomp/Ninja.Gaiden.II-Zen/main/quick-install.sh | bash
   ```

   It asks for Apple's Command Line Tools if they are missing, downloads this project to
   `~/Ninja.Gaiden.II-Zen` and opens the **Zen Installer**.

   Add the path to your game at the end and the installer opens with it already picked:

   ```sh
   curl -fsSL https://raw.githubusercontent.com/Zen-recomp/Ninja.Gaiden.II-Zen/main/quick-install.sh | bash -s -- ~/Downloads/ninjagaiden2.iso
   ```

   <details><summary>Without Terminal</summary>

   Download this repository (**Code → Download ZIP**, then unzip it into a folder without spaces in its
   path) and double-click **Install.command**. The first time, macOS may refuse it: open **System
   Settings → Privacy & Security** and click **Open Anyway**. It builds the Zen Installer from the source
   in that folder and opens it. The launcher's Update button needs the Terminal line above.

   The [Beta 2 zip](https://github.com/Zen-recomp/Ninja.Gaiden.II-Zen/releases/tag/v1.0.0-beta.2) works the same way.
   </details>

   <details><summary>With RecompLauncher</summary>

   Pick your ISO or game folder in [RecompLauncher](https://recomplauncher.com). It builds the game, starts it and
   brings new versions. Saves, settings and logs stay in the game's folder there (`recompdata`).
   </details>

2. In the Zen Installer, click **Choose…** (or drop your ISO or game folder on the window), then click
   **Build Ninja Gaiden II**. Plan for 5 to 20 minutes; most of it is copying the disc's files and compiling.
3. Click **Open Game**. **Ninja Gaiden II** is now in `~/Applications`. Pick your settings and click **Play**.
4. **In the game, press <kbd>M</kbd>, or hold <kbd>Back</kbd> and press <kbd>Y</kbd> on the controller, to open the settings menu.** The game reminds you until you have opened it once:

   <p align="center">
     <img src="docs/images/hint.png" alt="The reminder: press M, or hold Back and press Y" width="620">
   </p>

If the build stops, the installer shows why. The whole log is in `~/Library/Logs/Zen Installer.log`; start again and it goes on where it stopped.

---

## The settings menu

**<kbd>M</kbd>** on the keyboard, **hold <kbd>Back</kbd> and press <kbd>Y</kbd>** on a controller, or <kbd>F1</kbd>. Choose with the arrow keys or the D-pad; <kbd>M</kbd>, <kbd>Esc</kbd> or <kbd>B</kbd> closes it. On a PlayStation controller, Back is the Create/Share button and Y is Triangle.

The launcher has the same settings, with a suggestion for your Mac.

| Setting | Values | What it does |
|---|---|---|
| **Resolution** | 720p, 1080p, 1440p, 4K | How sharp the picture is. This needs the most graphics power. "This screen" marks the one that fits your display. |
| **Frame rate** | 60, 120 (experimental) | 120 needs a 120 Hz screen and macOS 26. When your Mac has little time for the extra pictures, they get smaller or pause, and the game stays at 60. |
| **Anti-aliasing** | Game default, Off, 2x, 4x | Smooths jagged edges. |
| **Texture sharpness** | Game default, 2x to 16x | Keeps floors and walls clear in the distance. |
| **Upscaling** | Standard, MetalFX | How the picture is enlarged to your screen. MetalFX gives crisper edges. |
| **Picture** | Original shape; Fill, wider view; Fill, stretched | Keeps the game's 16:9 shape, or fills the whole screen. The wider view keeps the shapes. |
| **Field of view** | 80% to 130% | Higher shows more of the scene while you play. |
| **Performance overlay** | On, Off | The frame rate and a frame time graph. |
| **Health bar and counters** | On, Off | Hide them for a clean picture. |
| **Game HUD size** | 60% to 140% | The size of the health bar, counters and messages. |
| **Skip opening video** | On, Off | Used at the next start. |

**Where to start:**

| Your Mac | Resolution | |
|---|---|---|
| M1, M2, M3, M4 and newer, also Pro | **1440p** | Measured on an M1 MacBook Air with 8 GB: 60 frames a second |
| Max and Ultra chips | **4K** | Recommendation |

For more headroom, go one resolution down and switch Upscaling to MetalFX. Room to spare? Try 4x anti-aliasing and 16x texture sharpness. On a MacBook Air, which has no fan, a cool place helps in long sessions.

---

## What you need

- **A Mac with Apple silicon** (M1 or newer) and **macOS 15.2 or newer**.
- **About 10 GB of free space** when you start from an ISO: 7 GB for the game's files and the rest for the build. With an extracted folder, which is used where it is, 3 GB are enough.
- **Apple's Command Line Tools**, version 16.3 or newer. The install line asks for them if they are missing. Xcode and Homebrew are not needed.
- **An internet connection** for the build. It downloads the free [ReXGlue SDK](https://github.com/rexglue/rexglue-sdk) (34 MB) and checks its SHA-256.
- **Your own copy of the game:**

  | | |
  |---|---|
  | Game | Ninja Gaiden II, Xbox 360 disc, title ID `544307D5` |
  | Version | the disc as it is, **without a title update** |
  | Media ID | `69F555CB`, the World disc |
  | `default.xex` SHA-256 | `4e94213a502250f2b9186ab53867fe41aa5f5ba51bd30fc81ec35a77702fae30` |
  | Accepted | a disc image (`.iso`), either the full disc or only its game partition (XISO), or a folder with the disc's files and `default.xex` at the top |
  | Not accepted | the packed copy an Xbox 360 makes when it installs a game, compressed archives, other versions |

  The SHA-256 decides: the installer checks it before it copies anything big.

---

## Getting your game file

Have your own **`.iso`** of the game ready, then:

1. Run the install line from the [Quick start](#quick-start). The **Zen Installer** opens.
2. Click **Choose…** and pick your `.iso`, or drop it on the window. It checks by itself that this is the [right version](#what-you-need).
3. Click **Build Ninja Gaiden II** and wait until it is done.
4. Click **Open Game**, then **Play**.

A folder with the game's files and `default.xex` at the top works too. The installer copies what it needs out of an ISO, so the game does not need the ISO afterwards. A folder is used where it is, so keep it there.

**This project never links to game downloads and does not help find them; issues that ask for them are closed.**

---

## Controls

Connect a controller over Bluetooth or USB before or while you play. The keyboard acts as a controller too. These are its keys at the start; the launcher changes them under **More options → Controller and keyboard**:

| Controller | Keyboard | | Controller | Keyboard |
|---|---|---|---|---|
| Left stick (move) | <kbd>W</kbd> <kbd>A</kbd> <kbd>S</kbd> <kbd>D</kbd> | | Right stick (camera) | Arrow keys |
| A (jump) | <kbd>Space</kbd> | | B (projectile, bow) | <kbd>L</kbd> or <kbd>Backspace</kbd> |
| X (quick attack) | <kbd>J</kbd> | | Y (strong attack) | <kbd>K</kbd> |
| Left trigger (block) | <kbd>Q</kbd> | | Right trigger (reset camera) | <kbd>R</kbd> |
| Left shoulder (first-person view) | <kbd>F</kbd> | | Right shoulder (interact) | <kbd>E</kbd> |
| Press left / right stick | <kbd>C</kbd> / <kbd>V</kbd> | | D-pad | <kbd>Shift</kbd> + arrow keys |
| Start | <kbd>Return</kbd> | | Back | <kbd>Tab</kbd> |
| | | | **Settings menu** | <kbd>**M**</kbd> or <kbd>F1</kbd> |

---

## What stays on your Mac

| What | Where |
|---|---|
| The app | `~/Applications/Ninja Gaiden II.app`, or the folder you chose |
| Settings and saves | `~/Library/Application Support/ng2` |
| Shader cache | `~/Library/Caches/ng2` |
| The game's files, copied from an ISO | `~/Library/Application Support/ng2/game` (6.7 GB) |
| This project, for updates | `~/Ninja.Gaiden.II-Zen` |
| Logs | `~/Library/Application Support/ng2/logs` and `~/Library/Logs/Zen Installer.log` |

The compiler's files are kept, so that an update builds only what changed. **Free Up Space** in the installer removes them, or `mac/cleanup.sh` in Terminal. The app, the game's files and your saves are never touched.

To remove everything, delete all of these. The game's files are inside the settings folder, so **your saves go with it**. The launcher can back them up first: **More options → Saved game**.

---

## Updating

Click **Update** in the launcher, or paste the install line from [Quick start](#quick-start) again and build. Only what changed is built. Your saves and settings stay, and the app you have keeps working until the new one is complete. [What's new](WHATS_NEW.md)

---

## Good to know

- **Apple silicon only**, macOS 15.2 or newer.
- **Offline play, the game on the disc.** Xbox LIVE features and add-ons are not part of the port.
- **This version of the game only:** the disc without a title update, see [What you need](#what-you-need).
- **The first minutes:** your Mac prepares the shaders of each new place once and keeps them.
- **Signed on your Mac:** you build the app yourself, so it is not notarized by Apple.

---

## Build it by hand

```sh
git clone https://github.com/Zen-recomp/Ninja.Gaiden.II-Zen.git ~/Ninja.Gaiden.II-Zen
cd ~/Ninja.Gaiden.II-Zen
mac/setup.sh /path/to/ninjagaiden2.iso        # or the folder with default.xex; ends with ~/Applications/Ninja Gaiden II.app
```

`mac/setup.sh` skips finished steps, so you can stop it and start it again. After the first time it needs no path.

| Script | What it does |
|---|---|
| `mac/setup.sh --app-folder <folder> <game>` | Puts the app somewhere else |
| `JOBS=2 mac/setup.sh` | Fewer compilers at once. The default is one for every 2 GB of memory |
| `mac/update.sh` | Gets the newest version and builds what changed |
| `mac/cleanup.sh` | Removes the compiler's files; `--all` also the built game and the SDK |
| `mac/run.sh` | Starts the built game without the app, in a window |

Everything made from your game (`ng2/generated`, `ng2/out`, `ng2/assets`) is git-ignored: never commit it.

---

## Why not CrossOver?

CrossOver and Wine run **Windows** programs, and this 2008 version of *Ninja Gaiden II* never came out for Windows. It is an Xbox 360 game, so there is nothing to install in CrossOver.

What you could run there is a Windows program that plays the Xbox 360 version, such as an emulator. The game then goes through several layers on its way to your Mac:

| | Windows emulator in CrossOver | This project |
|---|---|---|
| **The game's code** | PowerPC, translated to Intel code while you play, then to ARM by Rosetta | PowerPC, translated to ARM once, when you build it |
| **Graphics** | Xbox 360 to Direct3D or Vulkan, then to Metal | Xbox 360 straight to Metal |
| **Windows layer** | Wine | None |
| **On your Mac** | A Windows program in a CrossOver bottle | A normal Mac app with Game Mode, MetalFX and its own settings menu |
| **Price** | CrossOver is a paid app | Free and open source |

CrossOver is great for Windows games. For this version, a native app is the shorter way. Either way you need your own copy of the game.

---

## How it works

1. **Read:** `mac/launcher/xiso.cpp` copies the files out of the disc image and checks the version.
2. **Translate:** the recompiler of the [ReXGlue SDK](https://github.com/rexglue/rexglue-sdk) turns the PowerPC program in `default.xex` into C++. The files in `ng2/config` say where our own code hooks in, and `tools/patch_*.py` make the result faster on Apple chips.
3. **Compile:** Apple's compiler builds it for ARM64.
4. **Run:** the SDK's runtime stands in for the console's system. Our hooks (`ng2/src`) take over the game's Direct3D calls and hand them to the Metal renderer (`render/metal`), which translates the console's shaders to Metal's language on your Mac (`render/shader`).
5. **Start fast:** `mac/data/shader_list.bin` lists checksums and options of the shaders the game uses, never their code, so your Mac can prepare them early.

---

## Rules for forks and downstream releases

This project shares **only** its own source code and build scripts. Every player builds from their own copy. Forks, mirrors and later releases must do the same.

**Never distribute any of these:**

| Content | Reason |
|---|---|
| Disc images, extracted folders, `default.xex`, title updates | Copyrighted game files |
| Models, textures, sounds, videos, text of the game | Copyrighted game data |
| **Generated C++** (`ng2/generated`) | A mechanical translation of the game's code |
| **Built programs** (`ng2`, `Ninja Gaiden II.app`) | They contain the game's code |
| Shader caches, `vertex_layouts.txt`, saves, memory dumps, GPU captures | Made from game data |

`tools/release_check.sh` looks for all of this. Run it before you publish. If you find game content here or in a fork, please open an issue without attaching it, so that it can be removed at once.

---

## Credits

**This port would not exist without these projects.** Please visit them, star them and support them.

### The foundation

| Project | What this port owes them |
|---|---|
| **[ReXGlue SDK](https://github.com/rexglue/rexglue-sdk)** by Tom (crack), Rien (graine), Carlos Estrague (mrcmunir) and contributors | **The recompiler and the runtime.** It turns the game's PowerPC code into C++ and stands in for the console's system: memory, threads, files, sound and input. Every start of the game runs on their work. (BSD 3-Clause) |
| **[Xenia project](https://github.com/xenia-project/xenia)** by Ben Vanik and contributors | **The years of Xbox 360 research** that ReXGlue is built on. Our renderer also follows Xenia for the graphics chip's registers, shader instructions, texture layouts and number formats. (BSD 3-Clause) |
| **[pgr4-native](https://github.com/shaunsingh/pgr4-native)** by shaunsingh and its authors | **The map of the console's Direct3D library.** Our Direct3D hooks and the reading of the graphics state come from it, and parts of our renderer follow it. (MIT) |

pgr4-native names the projects it grew from: [safzanpirani/pgr4-native](https://github.com/safzanpirani/pgr4-native), [MTR-PGR4](https://github.com/MissingThePixel/MTR-PGR4), [PGR4-Recomp](https://github.com/beatrixzy/PGR4-Recomp) and [Xenia Canary](https://github.com/xenia-canary/xenia-canary). ReXGlue thanks [XenonRecomp](https://github.com/hedge-dev/XenonRecomp) and [rexdex's recompiler](https://github.com/rexdex/recompiler). Our thanks go to all of them too.

### Also part of it

- **[IzunaRecomp](https://github.com/YaibaKamikaze/IzunaRecomp)** by its contributors, with **Ninja's Dawn** by TheSaltTrader: facts about this game's program and several fixes. (MIT)
- **[openNG2](https://github.com/KamiTK2/openNG2)** by KamiTK2: how the game keeps its HUD. (BSD 3-Clause)
- **[SDL](https://github.com/libsdl-org/SDL)**, **[Dear ImGui](https://github.com/ocornut/imgui)**, **[MoltenVK](https://github.com/KhronosGroup/MoltenVK)** and **[FFmpeg](https://ffmpeg.org)**, which come with the SDK.
- **Team Ninja**, who made the game.

### What we made

The Metal renderer and its shader translator (with the parts named above), the in-game settings menu, the wider view and HUD options, frame pacing, the tools that make the translated code faster on Apple chips, the launcher and the installer.

Which file follows which project, with the full licence texts: [`LICENSES`](LICENSES/README.md).

Do you like the project? <a href="https://buymeacoffee.com/zenrecomp">Buy us a coffee</a>.

---

## License and legal

The code of this project is under the **MIT License** ([`LICENSE`](LICENSE)). Other people's parts keep their own licences: [`LICENSES`](LICENSES/README.md).

No code, data or keys of Microsoft, Koei Tecmo or Team Ninja are in this repository.

*Ninja Gaiden* is a trademark of Koei Tecmo. *Xbox* and *Xbox 360* are trademarks of Microsoft. *Mac*, *macOS* and *Metal* are trademarks of Apple Inc. This project is not affiliated with or endorsed by Koei Tecmo, Team Ninja, Microsoft or Apple.

**Rights holders:** to have any material removed, please open an issue. It will be taken down promptly and without dispute.

<sub>Made with help from Claude (Anthropic), Gemini Neon (Google) and Astra (OpenAI GPT).</sub>
