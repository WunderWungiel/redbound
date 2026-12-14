# Building

Redbound for Symbian is built with qmake from the Qt SDK on Windows: `redbound.pro` is the one app project, and
`tests/tests.pro` is a desktop test harness built with the same C++03 compiler generation.

## Requirements

| What | Where |
| --- | --- |
| Qt SDK 1.2.1 (Nokia) with the **Symbian^3 Qt 4.7.4** target and the **Qt 4.8.1 desktop MinGW** kit | `C:\QtSDK` (the scripts use this path). The Symbian target brings GCCE 4.4.1, sbsv2 and QtMobility 1.2; the desktop kit brings MinGW g++ 4.4 |
| Git for Windows | Git Bash runs `scripts/setup-ka3d.sh` |
| KA3D engine | `scripts/setup-ka3d.sh` clones https://github.com/pent0/ka3d into `third_party/ka3d` (ignored by git) and applies `third_party/ka3d-patches/*.patch` |
| zlib, dr_libs, stb, PVRTC decompressor | Bundled in `third_party/` |

## Steps

Once, and again whenever a patch in `third_party/ka3d-patches/` changes, from **Git Bash**:

```bash
bash scripts/setup-ka3d.sh
```

Then from **cmd or PowerShell** (not Git Bash: the Symbian `env.bat` and sbsv2 expect a Windows shell):

```bat
build_tests.bat
check_qml.bat
build_symbian.bat
```

- `build_tests.bat` builds `tests\tests.pro` in `build-tests\` with Qt 4.8.1 MinGW (`-std=gnu++98`), runs every
  `test_*.exe`, and ends with `=== Tests OK ===` or `=== Tests FAILED ===`. The tests cover the game core (physics,
  triggers, rails), the `.deb` importer, touch and tilt input (with a fake platform), the audio mixer, texture
  conversion, the frame limiter, the foreground logic and the port menu's settings and language models. `hgr_dump` is
  built too, for inspecting `.hgr` scenes.
- `check_qml.bat` builds `tests\qml_check` in `build-qml\` and runs it, and ends with `=== QML OK ===` or
  `=== QML FAILED ===`. It uses the Qt 4.7.4 MinGW of the **Qt Simulator** (`C:\QtSDK\Simulator\Qt\mingw`, part of
  the Qt SDK), which has `com.nokia.symbian 1.1`. It loads every file in `qml.qrc` and pushes every menu page, and
  fails on a component error, a QML warning, a `.qml` missing from `qml.qrc`, a `Page` without
  `orientationLock: PageOrientation.LockLandscape`, or a text key missing from `en.lang`. The desktop tests and the
  Symbian compiler never read the QML, so run it after any change under `qml/`.
- `build_symbian.bat [release|debug] [unsigned]` calls `C:\QtSDK\Symbian\SDKs\Symbian3Qt474\env.bat`, runs
  `qmake -spec symbian-sbsv2`, `make <conf>-gcce` and `make sis`, and ends with `=== Build OK ===` and the package
  name:
  - `redbound-1.2.0-symbian.sis`, signed with the SDK's self-signed certificate (default);
  - `redbound-1.2.0-symbian-unsigned.sis` with `unsigned` (`createpackage -o`).

## Rules for the build files

- **In-source build only.** Qt 4.7 with sbsv2 does not support shadow builds, so `build_symbian.bat` builds in the
  repository root. The generated files (`Makefile*`, `bld.inf`, `*.mmp`, `*.pkg`, `*.rss`, `*.loc`, `*.mk`,
  `moc_*.cpp`, `qrc_*.cpp`, `*.sis`, `*.sisx`) are ignored by git. The desktop harness can shadow build and uses
  `build-tests\`.
- **QML:** every file under `qml/` is listed in `qml.qrc`, which compiles it into the binary; nothing is deployed
  next to the executable. `make` only tracks `qml.qrc`, not the files it lists, so both `check_qml.bat` and
  `build_symbian.bat` delete the generated `qrc_qml.cpp` to have it written again.
- **Editing `.pro` and `.pri` files:** each `SOURCES`/`HEADERS` entry goes on its own line, every line but the last
  ends with ` \`, and there is never a literal `\n` in the file. Check with `grep -nF '\n' *.pro *.pri`.
- The sources are split into `.pri` files: `game/game.pri` (core), `ka3d.pri` (the engine), `redbound_image.pri`
  (image and PVR loading), `launcher.pri` (importer and paths, with `zlib.pri`), and `redbound_core.pri`, which
  includes those four and adds the rest of `port/` and `third_party/`. `redbound.pro` includes `redbound_core.pri` and
  adds `app/`, `port/platform` and `port/audio`. A new file goes in the `.pri` that matches it, so the tests that
  include that `.pri` get it too.
- Version: only `VERSION` in `redbound.pro`. The code gets it as `REDBOUND_VERSION` (`port/Version.h`), and
  `build_symbian.bat` reads it for the `.sis` name. `.sis` limits:
  major 0-127, minor 0-99, patch 0-32767, and never lower than an installed version.
- Symbian identity: UID3 `0xE5B0D3A1`. It also appears in the `redbound_lang` deployment path in `redbound.pro`.

## What the package contains

- `redbound.exe`, with an 80 KB stack (`0x14000`) and a heap of 1 to 64 MB.
- The icon, `platforms/symbian/icon.svg` (SVG Tiny 1.2, made from `assets/icons/icon.svg`; Tiny 1.2 has no arc
  command in paths, so arcs are written as cubic curves). The menu shows the name *Redbound*.
- The gear for the pause screen, `assets/ui/settings.png`, in `!:/private/E5B0D3A1/assets/ui/`.
- The languages, `assets/lang/*`, in `!:/private/E5B0D3A1/assets/lang/`, where `port/overlay/I18n.cpp` looks next
  to the executable. A `lang/` folder in the data folder is searched first, so languages can be added or changed
  without reinstalling.

The package declares a dependency on Qt Quick Components for Symbian 1.1 (UID `0x200346DE`, added by
`CONFIG += qt-components`). It does not depend on the Qt and QtMobility `.sis` files: Anna and Belle have them; on
Symbian^3 install the Qt 4.7.4 and QtMobility 1.2 runtimes from the Qt SDK first.

## Debugging on the phone

Everything goes to `redbound.log` in the data folder (`F:/Redbound`, else `E:/Redbound`, else `C:/Data/Redbound`),
with `Component:` prefixes (`GL:`, `Audio:`, `Import:`, `Perf:`, `Window:`, `Symbian:`...). The previous run is kept
as `redbound.previous.log`. `Perf:` lines every 5 seconds give the frame rate, the time spent in update, render,
present and the limiter, and the texture memory.

## Data locations

| | Symbian |
| --- | --- |
| Imported game data | `<data folder>/data` |
| Settings (`config.ini`) | `<data folder>/config.ini` |
| Level 2 records | `<data folder>/level2.scores` |
| Log | `<data folder>/redbound.log` |
| Extra languages | `<data folder>/lang/` |

The data folder is the first of `F:/Redbound`, `E:/Redbound`, `C:/Data/Redbound` that already holds imported data,
else the first one that can be written. The import screen looks for the `.deb` in the root, `Download`, `Downloads`,
`Redbound` and `Others` folders of the same drives (`Paths::debSearchDirs()`).

## Supported game packages

The importer computes the SHA-256 of the chosen `.deb` and asks before keeping data from an unknown version; until the answer, the data already
in place is kept. Known
versions are listed in `supportedPackageHashes()` in `port/launcher/DebImport.cpp`:

| Package | SHA-256 |
| --- | --- |
| `Bounce_Evolution.deb` (Nokia N900) | `09e0b3abc8c422ffaa3a2fca7e796749d6ad6797137b840d84e28938c6401ab4` |
