# TimeManager for OBS Studio

[Italiano](README.it.md)

Timers, countdowns and clocks for live events, inside OBS Studio: the speaker's time on a confidence monitor, a countdown on the stream, the time of day, and messages to the speaker, put on air with **TAKE**.

<img src="docs/images/timemanager-styles.png" alt="The TimeManager style editor in OBS: elements and colours on the left, preview of a countdown with a message to the speaker on the right" width="800">

- **Timers**: countdown, stopwatch, countdown to a time of day ("until 14:30") and clock. Amber at the warning, red near the end, and counting over time (-00:12) if you want.
- **TAKE and Clear**: the selected timer is ready; TAKE puts it on air and starts it. Changing the selection never changes what is on air. The TAKE's transition is the Program's (Follow Program) or one of OBS's for TimeManager only, [FlyingLayers](https://github.com/YearNorth/flying-layers) included; the duration is OBS's.
- **Styles**: where and how the source shows the time, the timer's name, the message and the clock, placed with the mouse in an editor with a preview drawn by OBS. One style per timer; two presets, *Speaker* (full screen, for the stage monitor) and *Corner* (small, for the stream).
- **Scaletta**: the event's timers as a table, one row per talk, edited in place; a value given to the selected rows goes to all of them.
- **Push Message**: a message to the speaker, from the bubble at the top of the panel, shown and hidden with a fade.
- **Steady time**: timers run on the system's monotonic clock and are saved with the scene collection, so a timer keeps running at the right time after OBS restarts.
- **Speed**: bring a talk running late back into its slot, from −20% to +25% in steps of 5%. The speaker sees no jump; only the panel shows the speed.
- **OBS hotkeys** for TAKE, Clear, start/pause, reset, ±1 minute, speed, next and previous timer, and the message.
- **Remote control** through obs-websocket, which comes with OBS: Bitfocus Companion or a script can select, TAKE, Clear, start, pause, change and read the timers ([requests and event](docs/INTEGRATION.md#remote-control-obs-websocket)). Whoever has the obs-websocket password can put timers on air.
- Works on its own; with [EasyMatrix](https://github.com/YearNorth/easy-matrix) the speaker's monitor is just one of its outputs, and an [interface](docs/INTEGRATION.md) lets EasyMatrix's presets put a timer on air with their TAKE.

Requires OBS Studio 33.0.1 on macOS (Apple Silicon) or Windows (x64, or ARM64 with native ARM64 OBS).

TimeManager is **free and open source** (GPL-2.0-or-later), with no account or activation. If it is useful to you, you can support its development with an optional payment on [yearnorth.com](https://yearnorth.com/en/time-manager#get-plugin) or on [Buy Me a Coffee](https://buymeacoffee.com/yearnorth): nothing changes in the plugin.

## Download

Get the latest version from [Releases](https://github.com/YearNorth/time-manager/releases/latest):

| System | File |
| --- | --- |
| macOS, Apple Silicon | `TimeManager-<version>-macOS-arm64.zip` |
| Windows x64 (also Windows on ARM with OBS x64) | `TimeManager-<version>-Windows-x64.zip` |
| Windows on ARM with native ARM64 OBS | `TimeManager-<version>-Windows-arm64.zip` |

`SHA256SUMS.txt` lists the checksums of the downloads; it is not a digital signature. There is no package for Intel Macs or Linux.

## Install

**macOS.** Close OBS, then copy `time-manager.plugin` into `~/Library/Application Support/obs-studio/plugins/`. The package has an ad hoc signature and is not notarized: if macOS blocks it, open **System Settings → Privacy & Security** and choose **Open Anyway**, or run `xattr -cr` on `time-manager.plugin`.

**Windows.** Close OBS, then copy the `time-manager` folder into `C:\ProgramData\obs-studio\plugins\`, so that `C:\ProgramData\obs-studio\plugins\time-manager\bin\64bit\time-manager.dll` exists. For portable OBS use the `plugins` folder in its root. The DLL has no Authenticode signature.

Restart OBS and open **Docks → TimeManager**.

## Usage

1. Add the **TimeManager** source (Sources → + → TimeManager) to the scenes where the timer belongs: the speaker's monitor, the stream. It is as large as the canvas and transparent where nothing is drawn.
2. Open the **Scaletta** from the dock (list icon) and add your timers, one row per talk: name, kind, style, duration, warning times.
3. Select a timer: it is ready (orange dot). Press **TAKE**: it goes on air (red dot) and starts. **Clear** takes it off air.
4. For a **Push Message** to the speaker press the **bubble** at the top, type and press Return or the **eye**: it goes on air and the bubble stays red; a click on the eye takes it away.
5. Change where things are in the **style editor** (layers icon).

The full guide is in [English](docs/GUIDE_EN.md) and [Italian](docs/GUIDA_IT.md).

| Dock | What it does |
| --- | --- |
| i, Scaletta, Styles (top right) | About; the timers as a table; the style editor |
| Timer list | Red dot on air, orange dot ready; a play or pause mark once a timer has run. Drag to reorder, double click for its row in the Scaletta, right click to add, edit, duplicate or delete |
| Reset, −1, +1 (top left) | Back to the start, one minute less or more, on the selected timer |
| Transition | The TAKE's transition: Follow Program or one of OBS's |
| **TAKE** | Puts the selected timer on air and starts it (⌘/Ctrl+Return); a thin bar follows the transition |
| Start / Pause (beside TAKE) | Starts or stops the timer on air |
| Clear | Takes the timer off air |
| Bubble (top) | The Push Message to the speaker: text and eye to put it on air or take it away; red while on air |

## Build from source

The release packages are built and checked by the maintainer, then published on [Releases](https://github.com/YearNorth/time-manager/releases) with their checksums. The repository has no CI builds.

Everything builds from a Mac with the Command Line Tools (no Xcode): macOS against OBS 33.0.1 installed in `/Applications/OBS.app`, Windows as a cross build with clang-cl, lld and the Microsoft SDKs downloaded by xwin. Dependency hashes are pinned in the scripts.

```sh
python3 scripts/bootstrap-macos.py
cmake -S . -B build-release-mac -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES=arm64 -DCMAKE_OSX_DEPLOYMENT_TARGET=13.0
cmake --build build-release-mac --parallel 6
ctest --test-dir build-release-mac
```

```sh
scripts/bootstrap-windows-cross.sh        # add "arm64" for Windows ARM64
cmake -S . -B build-release-win -DCMAKE_TOOLCHAIN_FILE=cmake/windows-clang-cl.cmake -DCMAKE_BUILD_TYPE=Release
cmake --build build-release-win --parallel 6
scripts/check-windows-dll.sh build-release-win/time-manager.dll
```

`python3 scripts/package-release.py` builds the packages and `SHA256SUMS.txt` in `release/<version>`. How the code works: [docs/DEVELOPMENT_IT.md](docs/DEVELOPMENT_IT.md) (Italian).

## License

GPL-2.0-or-later, see [LICENSE](LICENSE) and [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md). TimeManager is a YearNorth product, an independent project not affiliated with OBS Studio. OBS and related marks belong to their respective owners.
