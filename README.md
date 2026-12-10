<p align="center"><img src="docs/art/logo-512.png" alt="OpenJamboree logo" width="160"></p>
<p align="center"><a href="https://recomplauncher.com"><picture><source media="(prefers-color-scheme: dark)" srcset="https://recomplauncher.com/assets/press/launcher/badge-light.svg"><img alt="Get it on RecompLauncher" src="https://recomplauncher.com/assets/press/launcher/badge-dark.svg" height="48"></picture></a></p>

# OpenJamboree

An unofficial native PC port of **Super Mario Party Jamboree** (Nintendo Switch, v1.1.0) made by static
recompilation. The game's ARM64 code is translated to C and compiled into a Windows module on your own PC; a runtime
provides the Switch OS services, the GPU (as OpenGL), audio and video. The game's data (models, textures, music) is
not compiled: the game reads it as it is from your dump.

**You need your own dump of the game.** This repository contains no game code, assets, keys or firmware, and it never
downloads any. Everything the game needs is read from your dump at build time and run time, and the dump is never
copied into or merged with the project.

Built on **SwitchRecomp by MZ Labs** (AGPL v3), with fixes for this game. See [Credits and licence](#credits-and-licence).

## Status

| Area | State |
| --- | --- |
| Boot, intro movie, title screen | works |
| Saves | created and loaded; intro skippable once a save exists |
| Menus, Party Plaza hub, tutorial, balloon tour, mode list | works |
| Boards | all seven load and play their first turn; Mega Wiggler's Tree Party plays further (minigame and back, autosave), 55-60 FPS. Full 10-turn parties not played through yet |
| Minigames | 107 of 112 played to the results in Minigame Bay (the other 5 are locked on the test save) |
| Fast-forward | F8 cycles 1x, 2x and 4x on OpenGL, F10 goes back to 1x. Actual speed depends on the scene and hardware |
| Hotkeys | the F1 menu's Hotkeys tab lists the function keys and changes them (also `[Hotkeys]` in `Jamboree.ini`) |
| Motion minigames | play as one Joy-Con: press F9, then the right stick (IJKL) tilts and O shakes |
| Dialogs, text, dice counters, character previews | render (they were clipped away before) |
| Party Plaza flyover | continuous paving and softer fountain highlights on Windows OpenGL |
| Board spaces | render along the paths |
| Minigame select | roulette over the board (bonus, 1 vs 3, 2 vs 2 and 4-player rounds seen) |
| Local multiplayer | **done**: each paired controller is its own player (up to 8, Xbox and Switch mixed), in the order they connect; player 1 also has the keyboard |
| Widescreen | 16:10, 21:9, 32:9 or the window's shape from the F1 menu (Graphics: Aspect ratio), applied straight away; the HUD keeps its normal shape in the middle. Some scenes show their edge at 32:9 |
| Button prompts | Follow the active Xbox or Nintendo Switch Pro Controller on Windows OpenGL, including the board turn menu and balloon destination selector. With several players they follow the player who pressed last |
| Tested on | Confirmed working on NVIDIA graphics (Windows 11, RTX 4060 Ti). **AMD graphics have known compatibility issues:** some Radeon cards (RX 9070, RX 7800 XT on driver 26.11.2) crash about 3 s in; 1.0.5 has a new fix, not yet confirmed on those cards (issue #32), and AMD integrated graphics (Ryzen Z1 Extreme) run but slowly. Intel graphics haven't been tested. Reports are welcome |
| macOS (Apple Silicon) | in development, not playable yet: the game builds and starts on a Mac, but there is no Mac renderer yet, so the window stays black after the startup screen. Build steps are in `docs/DEVELOPER_GUIDE.md` |
| Known issues | first entry to some boards stalls for a few seconds; occasional small lag spikes; the first time a new scene appears its shaders are compiled, which can hitch once; the Hot-Air Balloon map sometimes runs at 45-50 FPS for a whole session (restarting the game usually brings back 60); full 10-turn parties and later board events not yet played through (see the playtest log in the port notes) |

Full notes, every bug with its cause and fix, and the plan: [`docs/JAMBOREE_PORT.md`](docs/JAMBOREE_PORT.md). Changes
by release: [`docs/CHANGELOG.txt`](docs/CHANGELOG.txt).

## What you need

- Windows 10/11 x64 and a GPU with OpenGL 4.3 or newer, 4.6 recommended. NVIDIA graphics are confirmed working (tested
  on an RTX 4060 Ti); AMD graphics have known compatibility issues (see "Tested on" above). Keep the graphics driver up
  to date. About 15 GB free.
- Your own Super Mario Party Jamboree, dumped from your own Switch: the base game as a `.nsp` or `.xci` together with
  your `prod.keys`, or an unpacked folder with `exefs/` and `romfs/`. The port needs the game's **1.1.0** code. Newer
  copies of the game are 1.1.0 already. If yours is **1.0.0** (the launch build), add its **1.1.0 update** as well
  (Game files: "Add the 1.1.0 update", or a file with the update inside): setup builds from both. Later updates
  (2.x) have different code and aren't supported yet.

## Setup

**Release package (recommended).** Download `OpenJamboree-v<version>-Windows-x64.zip` from the
[latest release](https://github.com/ZabianGaming/OpenJamboree/releases/latest), unzip it into a folder of its own
(for example `C:\Games\OpenJamboree`, not inside Program Files) and run `OpenJamboree.exe`. Its
start screen has **Play**, **Settings**, **Game files** and **Tools**, and works with the mouse, the keyboard or a
controller. The first time, **Set up the game** opens Game files: pick your game file and `prod.keys` (it finds
`prod.keys` where Ryujinx and the yuzu family keep it, and offers a Jamboree `.nsp`/`.xci` it finds in your usual
folders), then press **Set up**. It checks the copy in seconds, fetches GCC once (hash-checked), unpacks the game with
your keys and recompiles it (10 to 30 minutes the first time). After that, **Play** starts the game.

**Updating.** When a new release is out, the start screen offers it at the top right: press **Update**. It downloads
the release (about 36 MB), checks it, installs it over this folder and restarts. The next **Play** brings the game up
to the new release first (usually seconds, as it reuses what the last setup kept). Your saves, settings and the built
game stay. **Tools > Undo the last update** goes back to the version before. Unzipping a new release over the same
folder by hand works too.

> **Windows protected your PC?** `OpenJamboree.exe` isn't code-signed, so SmartScreen warns the first time. Choose
> **More info**, then **Run anyway**. Some antivirus programs also flag the game's freshly compiled
> `Jamboree_code.dll`; it is built on your PC from your own dump. If yours quarantines it, allow the OpenJamboree
> folder and press **Build again** in Game files.

- **Settings**: fullscreen, console mode, language, resolution scale, texture filtering, shadows, the FPS limit and
  counter, the mouse and the button layout, saved to the game's `.ini` (most also change in game with F1).
- **Tools**: back up your saves, open the saves, game and log, create a desktop shortcut, check for and install
  updates, undo the last update, report a problem. A newer release is also offered at the top right of the start screen.
- Everything goes into `recompdata/` next to `OpenJamboree.exe`: the unpacked game in `dump/`, and the built game
  (`game/Jamboree.exe`) with its `.ini`, saves (`game/Jamboree_data/save/`), captures and caches in `game/`.
  `OpenJamboree.exe --play` starts the game without the start screen.
- **Keep your dump.** The game reads its data from it every time it runs. If you picked a folder, leave it where it
  is; if you picked a `.nsp`/`.xci`, the game uses the copy unpacked into `recompdata/dump/` (keep the file as a
  backup anyway).

**RecompLauncher.** The release carries [`recomplauncher.json`](recomplauncher.json). Easy Setup asks for your game
file (or folder) and, for a `.nsp`/`.xci`, your `prod.keys` (and `title.keys` if the `.nsp` has no ticket), runs the
same build as its setup step, and **Play** starts `OpenJamboree.exe --play`, which waits for the game so the launcher
can time the session and back up your saves. The game's page shows the same settings as the start screen (they edit
the same `Jamboree.ini`), and the launcher installs new releases itself, so OpenJamboree's own update check is off
there. Keys and the game stay on your PC.
It needs RecompLauncher 0.90.0-beta.68 or newer: older versions stop a setup step after 5 minutes, so setup says to
update the launcher straight away instead of failing with "Its setup step took too long".

## Controls

**Controllers.** Xbox and Nintendo Switch Pro Controllers work; setup supplies SDL3 for native controller detection.
Each controller is its own player for local multiplayer, in the order they connect: the first is player 1 (which
also has the keyboard), the next player 2, and so on. A controller keeps its player while it stays connected.
`multi_controller=0` in the `.ini` makes every controller play as player 1.
Button prompts on OpenGL follow the controller used last, so on the board they show the layout of the player whose
turn it is (all players share one set of prompts, so they show one layout at a time). A confirms the
selected Dice Block or balloon destination, X opens Look Around and Y opens Board. `pad_buttons=1` in the `.ini`
forces Switch positions on any controller.

**Keyboard.**

| Switch | Keys |
| --- | --- |
| D-pad | arrows |
| Left stick / right stick | W A S D / I J K L (or the mouse, see F1) |
| A, B, X, Y | X or Space, Z, C, V (C opens Look Around, V opens Board) |
| L, R, ZL, ZR | Q, E, 1, 3 |
| +, - | Enter, Backspace |
| Stick clicks | U, O |

**F1** opens the settings menu in game, with three tabs (Q / E or Tab switch them): **Controls** (mouse, audio, the
key list), **Hotkeys** and **Graphics** (resolution, aspect ratio for widescreen and ultrawide screens, texture filtering, FPS limit and counter, shadows). It works with
the keyboard, the mouse and a controller. Hold **Esc** for 1.5 s to quit (a tap does nothing).

**Hotkeys.** The defaults:

| Key | Action |
| --- | --- |
| F3 | screenshot |
| F4 | FPS limit on / off (60 or unlimited) |
| F5 | diagnostic trace (to `captures/`, for bug reports) |
| F6 | record an `.mp4` video (Windows) |
| F7 | full-resolution PNG |
| F8 | fast-forward: 1x, 2x, 4x (OpenGL) |
| F9 | player 1: Pro Controller / one Joy-Con (motion minigames: the right stick tilts, O shakes; saved as `single_joycon=`) |
| F10 | back to normal speed (1x) |
| F11 or Alt+Enter | fullscreen |

To change one, open the **Hotkeys** tab, select the action and press Enter (or A) and then the new key, or step with
Left / Right. Allowed keys: F2 to F12, Insert, Delete, Home, End, Page Up, Page Down, Pause and Scroll Lock. A key
already in use swaps with the old one. They're saved as `key_*=` under `[Hotkeys]` in the `.ini`. F1 always opens the
menu.

Fast-forward: the window title shows the target speed; the actual speed depends on the scene and your hardware, and
higher speeds raise the live audio pitch. The game starts at 1x. Starting a recording returns it to 1x and holds it
there until the recording stops.

## Options

`recompdata/game/Jamboree.ini` is rewritten on every start with all the available keys and their help. Most options
apply while the game runs; docked, language, fullscreen and frame generation apply on restart. The ones you're most
likely to want:

| Option | Meaning |
| --- | --- |
| `docked=0` | 1 = TV mode (1080p), 0 = handheld (720p) |
| `language=1` | game language (the `.ini` lists the numbers) |
| `resolution=1` | internal 3D resolution scale, 0.25 to 4 (also F1) |
| `aspect_ratio=16:9` | picture shape: 16:9 like the console, 16:10, 21:9, 32:9 or `window` to fill the window; wider shows more of the scene at the sides, with the HUD at its normal shape in the middle (also F1) |
| `fps_limit=60` | 60 FPS like the console (an old `1` is read as 60), 30, 90 or 120 = other caps, 0 = unlimited (also F1) |
| `shadows=1` | 0 skips shadow maps (faster on weak GPUs) |
| `anisotropic_filtering=0` | 0 = the game's setting, 2 / 4 / 8 / 16 = sharper textures at an angle (also F1) |
| `show_fps=0` | 1 = FPS counter in the top-left corner (also F1) |
| `pad_buttons=0` | 1 = Switch button positions on any controller |
| `multi_controller=1` | 1 = one player per controller, 0 = every controller plays as player 1 |
| `key_*` | the hotkeys (see above) |
| `lsfg=1` | frame generation with your own copy of Lossless Scaling (its `Lossless.dll` is read at run time, never included or copied) |
| `log=1` | 2 = log everything (for bug reports) |
| `crash_dump=0` | 1 = when the game crashes, also write a small `crash_*.dmp` (call stacks and program files, none of the game's memory) next to the log. Only when a bug report asks for it |

## If something goes wrong

- Report it with **Tools > Report a problem** on the start screen. It opens the
  [bug report form](https://github.com/ZabianGaming/OpenJamboree/issues/new?template=bug_report.yml) with your
  OpenJamboree version, graphics card and Windows filled in, and shows the log in Explorer to attach:
  - `recompdata/game/Jamboree.log` for the game (**Tools > Open the game's log**). Starting the game again keeps the
    run before as `Jamboree.prev.log`, so a crash's log survives one restart.
  - `recompdata/setup.log` for an install that failed (`setup.prev.log` is the attempt before).
  - A `crash_*.dmp` only when asked: set `crash_dump=1` under `[Debug]` in `Jamboree.ini` and make it crash again.

  The F5 trace goes to `recompdata/game/captures/`, and `performance.txt` summarizes slow frames.
- AMD graphics have known compatibility issues: a crash a few seconds in on some Radeon cards (1.0.5 has a new fix,
  not yet confirmed, issue #32) and low frame rates on handheld chips. Intel graphics haven't been tested. The game says so once on
  those cards; reports with the log help get them working.
- If the F1 menu has no Hotkeys tab, the game is running an older runtime: build the game again from **Game files**.
- The game can't find its data: the dump was moved or deleted. Pick it again in **Game files** and press **Build
  again**.

## Developers

**From source.**

1. Run `recompiler\Install.bat` once. It downloads Python, GCC with its C++ compiler and SDL3 (hash-checked) into
   `deps\`. Then build the runtime with `recompiler\build_runtime.bat`.
2. Build the start screen into this folder with `launcher\build_launcher.ps1` (needs the .NET 10 SDK).
3. Run `OpenJamboree.exe` and set up the game from Game files, the same as a release. A checkout works as a release:
   everything goes into `recompdata/`.

The [developer guide](docs/DEVELOPER_GUIDE.md) covers building, the code layout, logs and traces, and
[`docs/REGRESSION.md`](docs/REGRESSION.md) the checks before a release.

**Recompiling by hand.** The recompiler (SwitchRecomp) works on any folder with `exefs/` and `romfs/`, for example
one extracted with hactool and your own keys:

```
hactool -k prod.keys --exefsdir=exefs --romfsdir=romfs game.nca
deps\python\python.exe recompiler\switchrecomp.py C:\path\to\game -o MyGame
```

Options: `--native` (optimize for your CPU), `-O 3`, `--jobs N`, `--cc tcc` (TCC compiles in seconds, the game runs
slower; GCC is the default when `deps\gcc` exists). A big game takes several minutes with GCC the first time; later
runs reuse what didn't change. The output is `MyGame.exe` (the runtime), `MyGame_code.dll` (the game code as
x86-64), `MyGame_data\` (saves and the game's title and icon) and `MyGame.ini`. The exe and the dll have to come from
the same game version.

## Never commit or share

The `.gitignore` blocks these, but check `git status` before every push:

- the dump (`exefs/`, `romfs/`, `control.nacp`, any `.nsp/.xci/.nca/.nso/.nro`), keys, firmware
- anything under `recompdata/` or `games/`: the built game, `*_code.dll`, `*_build/` (the game's code as C), `*_data/`, saves
- shader caches, captures, screenshots, logs, `threads.txt`, `.hints`, anything in `_work/` (it is ignored as a whole)
- tokens or credentials of any kind

## What's in this folder

| | |
| --- | --- |
| `OpenJamboree.exe` | the start screen: Play, Settings, Game files, Tools |
| `recompdata/` | everything made for you: the unpacked game, the built game (`game/Jamboree.exe`), saves, settings, backups |
| `docs/` | the changelog, port notes, the developer guide, regression checks, the logo |
| `launcher/` | the start screen's source (`app/`) and the setup, build and release scripts |
| `recompiler/` | the recompiler (SwitchRecomp) and the runtime it puts in each game (`bin/`) |
| `runtime/` | the runtime's source |
| `tools/` | `get_deps.py` (the pinned, hash-checked downloads) and `dev/`: the developer build and test scripts (`run.ps1`, `playtest-build.ps1`, `build.py`, replays, `replay.c`, `tools_sym.py`) |
| `deps/` | downloaded tools: GCC, Python, SDL3 (not in git) |
| `_work/` | local scratch for test output, logs and the save library (not in git) |
| `LICENSE.txt`, `NOTICE.txt` | the AGPL v3, and its additional terms, credits and third-party licences |
| `recomplauncher.json` | the Recomp Launcher manifest |

## Credits and licence

- SwitchRecomp by MZ Labs: recompiler, runtime and tools, under the GNU AGPL v3 ([`LICENSE.txt`](LICENSE.txt)) with
  the additional terms in [`NOTICE.txt`](NOTICE.txt). Free to use, modify and share; any copy, fork or derived work
  has to stay under the same licence, publish its source, credit "SwitchRecomp by MZ Labs", keep `NOTICE.txt` and keep
  the SwitchRECOMP startup screen (logo and copyright notice) that every recompiled game shows when it starts.
- Fixes from the SwitchRecomp fork by Mythrax-ZS (Apache 2.0, those parts keep that notice): GPU memory mapping and
  nvdrv limits, atomic loads and stores with real acquire/release ordering, IPC and file system bounds checks, save
  data types and SIMD rounding.
- The `OpenJamboree.exe` start screen is based on the launcher of [mkw-recomp](https://github.com/adriadam10/mkw-recomp)
  by adriadam10 (MIT): its layout and pages are the model for ours, rewritten in C#. The start screen links to it too.
- The `.nsp`/`.xci` setup and the Recomp Launcher manifest started from the
  [Fulixts/OpenJamboree](https://github.com/Fulixts/OpenJamboree) fork.
- Third-party components (OpenH264, Opus, the Hind font, stb_truetype, SPIRV-Cross, texture2ddecoder, TCC, Python,
  LibHac, .NET, SDL3 and GCC) keep their own licences, listed in `NOTICE.txt` and next to
  each component.
- Upstream SwitchRecomp readme: [`docs/SWITCH2RECOMP_README.md`](docs/SWITCH2RECOMP_README.md).

Not affiliated with or endorsed by Nintendo. Super Mario Party Jamboree and all related names are trademarks of
Nintendo. This project contains none of Nintendo's code or assets.
