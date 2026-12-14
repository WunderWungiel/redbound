# Redbound for Symbian^3 / Anna / Belle — Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Get Redbound (levels 1 and 2, audio, touch, tilt, vibration, `.deb` import) running natively on Symbian^3/Anna/Belle phones as a `.sis` built with the Qt 4.7.4 SDK, in C++03, with the code organised so a MeeGo Harmattan (N9, also Qt 4.7.4) build follows with little extra work.

**Architecture:** Replace SDL2 with a thin Qt 4 platform layer (`port/platform/`: a `QGLWidget` for GLES2, an input event queue, a clock, QtMobility sensors and haptics). Replace the SDL audio device with `QAudioOutput` for effects and `QMediaPlayer` for music. Keep the game's blocking per-level loop and pump `QCoreApplication::processEvents()` once per frame. Rewrite all of our code, and the KA3D build, to C++03. Replace CMake with qmake. Drop Linux, Windows and Android, the Dear ImGui port menu, the update check and game controllers. Phase 2 brings back a port menu in Qt Quick.

**Tech Stack:** Qt 4.7.4 for Symbian (`C:\QtSDK\Symbian\SDKs\Symbian3Qt474`, GCCE 4.4.1, `symbian-sbsv2`), QtMobility 1.2 (QtSensors, QtFeedback, QtMultimediaKit), OpenGL ES 2.0, KA3D (GPL v2, pinned commit plus patches), zlib, dr_wav and dr_mp3, stb_image, the PVRTC decompressor. The desktop test harness uses Qt 4.8.1 MinGW (`C:\QtSDK\Desktop\Qt\4.8.1\mingw`, g++ 4.4.0).

**Spec:** No separate spec. This plan is the spec. The decisions it rests on are in "Decisions" below, and the reference project is `~/Documents/Symbisend` (its `CLAUDE.md`, `build_symbian.bat`, `Symbisend.pro`, `docs/harmattan-port-audit.md`).

---

## Decisions (made for this plan; change them here first if you disagree)

1. **One platform layer, two targets.** Every Symbian-only line goes behind `#ifdef Q_OS_SYMBIAN`. Harmattan gets `#ifdef MEEGO_EDITION_HARMATTAN` later. The rest of the code may assume only Qt 4.7 and QtMobility 1.2.
2. **No SDL.** SDL2 has no Symbian port, and SDL 1.2's port has no GLES2. Qt already gives us GLES2, touch, keys, audio, sensors and haptics.
3. **Keep the blocking loop.** `LevelSession::run` keeps its `while` loop. `Platform::pollEvents()` calls `QCoreApplication::processEvents()` and then drains a queue that the widget fills. We never call `QApplication::exec()` once a level is running. This keeps the diff to `LevelSession` small.
4. **C++03 everywhere, enforced by the compiler.** Both GCCE 4.4.1 and desktop MinGW g++ 4.4.0 build with `-std=gnu++98`. No `auto`, lambdas, range-for, `nullptr`, `override`, `enum class`, `constexpr`, `std::function`, smart pointers, `std::thread`/`mutex`/`atomic`, `unordered_map`, in-class member initialisers, brace initialisation, `std::move`, `vector::data()`, `string::back()`/`pop_back()`.
5. **`game/` stays free of Qt** (pure C++03 and the standard library), so its unit tests build with a bare compiler. `port/` and `app/` may use Qt 4.7 classes (`QSharedPointer`, `QScopedPointer`, `QMutex`, `QElapsedTimer`, …) where a standard type is missing.
6. **The port menu (Dear ImGui) goes in Phase 1.** ImGui 1.91.8 needs C++11 and SDL. Phase 1 has no in-game settings: defaults come from `config.ini`, which can be edited by hand. Phase 2 rebuilds the menu as a Qt Quick 1.1 page using Qt Quick Components for Symbian (`com.nokia.symbian 1.1`), shown instead of the GL view while the game is paused. That follows Symbisend's pattern and its "separate QML tree per platform" advice for Harmattan.
7. **The import screen is a plain QWidget page shown before the GL widget exists,** because the original fonts and sprites aren't there before the import. It finds `.deb` files by itself in known folders and also offers `QFileDialog::getOpenFileName` (native Avkon dialog on Symbian). The import runs in a `QThread` and streams the file, without loading the whole `.deb` into memory.
8. **zlib is vendored** (`third_party/zlib`, upstream 1.3.1, unmodified). The same code then runs in the desktop tests and on the phone, and we don't depend on Open C's libz.
9. **Music uses `QMediaPlayer` on the MP3/WAV file directly** (hardware decoding on Symbian, GStreamer on Harmattan). Sound effects stay in our own mixer, fed to `QAudioOutput` in pull mode. Music is never fully decoded into RAM: a 3-minute stereo track would take about 32 MB.
10. **The desktop harness only tests.** `tests/tests.pro` (Qt 4.8.1 MinGW) builds the unit tests and `hgr-dump`, which proves that `game/`, KA3D and the launcher compile as C++03 with the same compiler generation. The game itself runs only on the phone (desktop Qt 4 has no GLES2 and Qt 4.7 has no `QGLFunctions`). Verifying gameplay means installing on a real device, as for Symbisend.
11. **Self-signed `.sis`.** No restricted capabilities are needed (`TARGET.CAPABILITY` stays empty), so `make sis` with Qt's default self-signed certificate is enough. `build_symbian.bat unsigned` also produces Symbisend-style unsigned packages.
12. **Data, config and log live together** in the first writable directory among `F:/Redbound`, `E:/Redbound` and `C:/Data/Redbound`, in that order. An existing import wins over the order. A user can see and delete it over USB.

## Global Constraints

- Qt **4.7.4** API only, both platforms (the phone may run 4.8, but we compile against 4.7.4). No `QJsonDocument`, `QGLFunctions`, `QOpenGL*`, or new-style `connect`. Use `SIGNAL()`/`SLOT()`.
- QtMobility **1.2**: `CONFIG += mobility`, `MOBILITY += sensors feedback multimedia`.
- C++ dialect: `-std=gnu++98` (GCCE default). See Decision 4 for the banned list.
- Symbian identity: `TARGET = redbound`, `symbian:TARGET.UID3 = 0xE5B0D3A1` (unprotected test range), `VERSION = 1.2.0` (`.sis` limits: major 0-127, minor 0-99, patch 0-32767; never lower than an installed version).
- `symbian:TARGET.EPOCSTACKSIZE = 0x14000`, `symbian:TARGET.EPOCHEAPSIZE = 0x100000 0x4000000`, `symbian:MMP_RULES += ALWAYS_BUILD_AS_ARM`.
- No buffer larger than 4 KB on the stack, in our code or in patched KA3D code (the stack is 80 KB). Move bigger buffers to the heap.
- **In-source build only** (Qt 4.7 + sbsv2 don't support shadow builds). Generated files (`Makefile`, `bld.inf`, `*.mmp`, `*.pkg`, `*.rss`, `*.loc`, `moc_*.cpp`, `qrc_*.cpp`, `*.sis`, `*.sisx`) are gitignored.
- In `.pro`/`.pri` files, each `SOURCES`/`HEADERS` entry goes on its own line, every line but the last ends with ` \`, and there is never a literal `\n` (check with `grep -nF '\n' *.pro *.pri`).
- Log messages stay English. Each line starts with a `Component:` prefix (`Audio:`, `Import:`, `GL:`, …). The log is the main debugging tool on the device.
- No game data is ever committed (the `.gitignore` rules stay).
- Paths in code use `/`, never `\`. Drive letters only in `Paths.cpp`, behind `Q_OS_SYMBIAN`.

## Review Focus

1. **The app goes to the background mid-level** (call, task switcher, screen lock). The game must pause and the audio stop. After returning, rendering resumes without a black screen, or the GL resources are rebuilt. The game must never panic. Pinned by Task 10's device check list and `Platform::isActive()`.
2. **Low graphics memory (GOOM).** The N8/E7/C7 have about 32 MB of graphics memory, and level 1 with decoded PVRTC textures as RGBA8888 may not fit. Pinned by Task 9 (16-bit textures by default, `graphics.textureScale`) and by logging how many bytes each texture takes.
3. **A `.deb` on a nearly full drive, or a truncated `.deb`.** The import must end with a readable error, remove the half-written data directory, and never mark the data as present. Pinned in Task 4 by `truncated_deb_fails_cleanly` and by `gameDataPresent` being false afterwards.
4. **Holding the screen with one or two fingers while a Symbian dialog or notification appears.** Touch events can stop without a `TouchEnd`. Pinned in Task 6: `FOCUS_LOST` must reset every finger (`PlayerInput::resetTouch()`).
5. **Frames longer than the audio buffer** (level loading, first frame): effects must not stutter forever, and music must not desync. Pinned in Task 7 (buffer of at least 250 ms, the mixer refills from `processEvents`, frame `dt` capped at 0.1 s as today).

---

## File Structure

```
redbound.pro                 NEW  the single Symbian/Harmattan app project (includes the .pri files below)
ka3d.pri                     NEW  KA3D sources via $$files(), include paths, defines
redbound_core.pri            NEW  game/, port/game, port/launcher, port/render/gles2, port/ui, third_party sources
build_symbian.bat            NEW  qmake + make + make sis (modelled on Symbisend's)
build_tests.bat              NEW  desktop harness: qmake tests/tests.pro with Qt 4.8.1 MinGW, mingw32-make, run tests
tests/tests.pro              NEW  subdirs: test_physics, test_triggers, test_rail, test_deb_import, hgr_dump
tests/support/MakeDeb.h/.cpp NEW  writes a test .deb (ar + GNU tar + gzip through zlib) without dpkg-deb
third_party/zlib/            NEW  upstream zlib 1.3.1, unmodified
third_party/ka3d-patches/0002-symbian-gcce.patch   NEW
port/platform/Input.h        NEW  Key enum, InputEvent struct
port/platform/Platform.h/.cpp NEW facade: ticks, events, keys, swap, size, tilt, vibrate, active
port/platform/GameWidget.h/.cpp NEW QGLWidget: turns Qt events into InputEvents
port/platform/ImportPage.h/.cpp NEW QWidget import screen + QThread worker
port/audio/Audio.h/.cpp      MOD  same public API; QAudioOutput mixer + QMediaPlayer music
port/audio/MixerDevice.h/.cpp NEW QIODevice that pulls from Audio::mix
port/launcher/DebImport.*    MOD  streaming import, DebImportProgress interface
port/launcher/Sha256.*       MOD  incremental Sha256 class (sha256Hex stays)
port/launcher/Paths.cpp      MOD  Symbian/Harmattan locations
app/*.cpp/.h                 MOD  C++03, SDL replaced by Platform
app/Devices.*                DEL  (controllers gone; tilt/haptics move to Platform)
port/overlay/                MOD  keep Config.* and I18n.* (C++03, no SDL); delete Overlay.*, UpdateCheck.*, AndroidBridge.*, Icons.h
platforms/symbian/icon.svg   NEW  SVG Tiny 1.2 icon for the .sis (from assets/icons/icon.svg)
DEL: CMakeLists.txt (all), cmake/, platforms/android, platforms/linux, scripts/setup-sdl2.sh, setup-windows.sh,
     package-linux.sh, package-windows.sh, third_party/imgui, third_party/gamecontrollerdb, tools/pvr2png/CMakeLists.txt
     (pvr2png can come back later as a tests.pro subdir if needed)
```

---

### Task 0: Device spike: QGLWidget GLES2 + touch + audio + tilt + haptics on the phone

The riskiest assumptions, checked before any port work. The result is a throwaway project in `spikes/glspike/` (deleted in Task 11). The real code copies its findings.

**Files:**
- Create: `spikes/glspike/glspike.pro`, `spikes/glspike/main.cpp`, `spikes/glspike/build.bat`

**Interfaces:**
- Produces: written findings at the top of `spikes/glspike/main.cpp` as a comment block `FINDINGS:`. Tasks 5-7 read them: whether `processEvents()` per frame keeps the window server happy, which `QAccelerometer` axis is "tilt right" in landscape, the touch event type actually delivered, and the `QAudioOutput` buffer size that doesn't stutter.

- [ ] **Step 1: Create a git branch:** `git checkout -b port/symbian`.
- [ ] **Step 2: Write `glspike.pro`:** `QT += opengl`, `CONFIG += mobility`, `MOBILITY += sensors feedback multimedia`, the UID, heap and stack values from Global Constraints, `symbian:LIBS += -llibGLESv2 -llibEGL`.
- [ ] **Step 3: Write `main.cpp`:** a `QGLWidget` subclass, `setAutoBufferSwap(false)`, `setAttribute(Qt::WA_AcceptTouchEvents)`, `setAttribute(Qt::WA_LockLandscapeOrientation)` (Symbian), `showFullScreen()`. Then a manual loop of 600 frames: `processEvents()`, `glClearColor` that cycles, one GLES2 triangle drawn with a shader, `swapBuffers()`. Log every `QTouchEvent`, `QMouseEvent` and `QKeyEvent` (type, ids, positions, `nativeScanCode`), the `QAccelerometer` reading every 30 frames, and a `QFeedbackHapticsEffect` (duration 50 ms, intensity 1.0) on each touch begin. Also play a 440 Hz sine from a `QIODevice` subclass through `QAudioOutput` (44100 Hz, stereo, 16-bit signed little-endian, `setBufferSize(44100*4/4)` = 250 ms) and one MP3 from `F:/Redbound/test.mp3 (or E:/... if the phone has no F:)` through `QMediaPlayer`. Write the log with `qInstallMsgHandler` to `F:/glspike.log` (falling back to `E:`, then `C:/Data`).
- [ ] **Step 4: Write `build.bat`:** copy Symbisend's `build_symbian.bat`, change the project name, keep `-o` unsigned packaging.
- [ ] **Step 5: Build.** Run: `spikes\glspike\build.bat`. Expected: `=== Build OK ===` and `glspike.sis`.
- [ ] **Step 6: Install on the device and check** (user does this): the triangle shows and the colours cycle in landscape; the beep is continuous, without crackling; the MP3 plays; touching vibrates; `F:/glspike.log` (falling back to `E:`, then `C:/Data`) has touch lines, accelerometer lines and no `ViewSrv` panic after 600 frames. Also press the menu key mid-run, come back, and check that drawing resumes.
- [ ] **Step 7: Write `FINDINGS:`** in `main.cpp` and commit:

```bash
git add spikes/glspike
git commit -m "Spike: QGLWidget GLES2, touch, QAudioOutput, QMediaPlayer, QAccelerometer and haptics on Symbian"
```

---

### Task 1: qmake test harness and C++03 `game/` core

**Files:**
- Create: `build_tests.bat`, `tests/tests.pro`, `tests/common.pri` (sets `QT -= gui core`, `CONFIG += console`, `CONFIG -= qt app_bundle`, `QMAKE_CXXFLAGS += -std=gnu++98 -Wall -Wextra`), `tests/test_physics/test_physics.pro`, `tests/test_triggers/test_triggers.pro`, `tests/test_rail/test_rail.pro`
- Modify: `game/include/redbound/*.h`, `game/src/*.cpp`, `game/tests/*.cpp`

**Interfaces:**
- Produces: `game/` compiles as C++03 with the same public names as today (`CollisionWorld`, `Ball`, `BallInput`, `RailTrack`, the Trigger and Action types). Later tasks keep using them unchanged.

- [ ] **Step 1: Write `build_tests.bat`:** set `PATH=C:\QtSDK\Desktop\Qt\4.8.1\mingw\bin;C:\QtSDK\mingw\bin;%PATH%`, build in `build-tests\` (desktop qmake allows shadow builds), run `qmake ..\tests\tests.pro -r` and `mingw32-make`, then run each `test_*.exe` and fail if any exits non-zero.
- [ ] **Step 2: Run it before converting.** Run: `build_tests.bat`. Expected: compile errors in `game/` from C++11/17 constructs. That is the failing test.
- [ ] **Step 3: Convert `game/` and `game/tests/` to C++03** following Decision 4. In-class initialisers become constructor init lists. `enum class X` becomes `struct X { enum Type {...}; };` (use `X::Type` where the old code had `X`). Lambdas become static functions or small functor structs. `std::function` becomes a small interface class with one virtual method. Range-for becomes an index or iterator loop. Keep the behaviour byte for byte. Don't refactor.
- [ ] **Step 4: Run.** Run: `build_tests.bat`. Expected: the three tests print their sections, with no `FAIL` lines and exit code 0.
- [ ] **Step 5: Commit:** `git commit -m "C++03 game core with a qmake test harness (Qt 4.8.1 MinGW, g++ 4.4)"`

---

### Task 2: KA3D builds with GCCE and with MinGW 4.4; `hgr-dump` as the KA3D smoke test

**Files:**
- Create: `third_party/ka3d-patches/0002-symbian-gcce.patch`, `ka3d.pri`, `tests/hgr_dump/hgr_dump.pro`
- Modify: `tools/hgr-dump/hgr-dump.cpp`, `tools/hgr-dump/NullContext.h` (C++03), `port/render/gles2/ImageLoader.*` and `third_party/pvrtc/*` only if they fail to compile, `scripts/setup-ka3d.sh` (no change expected: it already applies every `*.patch` in order)

**Interfaces:**
- Consumes: KA3D at commit `0efab4267897d62639ce0a5bbafdd63c4dcc71da` with `0001-linux-gcc-64bit.patch`. That patch already defines `PLATFORM_LINUX` for `__MINGW32__`.
- Produces: `ka3d.pri`, which adds `$$files()` of `source/{lang,io,io/std,math,math/std,gr,hgr}/*.cpp` minus `test.cpp`, `INCLUDEPATH += third_party/ka3d/include third_party/ka3d/include/config/linux`, `DEFINES += REDBOUND_KA3D_POSIX`, and the warning flags `-w -fpermissive`.

- [ ] **Step 1: Run `bash scripts/setup-ka3d.sh`** (Git Bash). Expected: `KA3D ready in .../third_party/ka3d`.
- [ ] **Step 2: Write `tests/hgr_dump/hgr_dump.pro`,** linking `ka3d.pri` and `redbound_image` sources, and add it to `tests.pro`. Run `build_tests.bat`. Expected: it fails, either on C++11 in `hgr-dump.cpp` or on KA3D under g++ 4.4. Record which.
- [ ] **Step 3: Make it build with MinGW:** convert `hgr-dump.cpp`/`NullContext.h` to C++03 and fix the KA3D issues in a new commit inside `third_party/ka3d`. Export it as `0002-symbian-gcce.patch` (`git -C third_party/ka3d diff > ...`).
- [ ] **Step 4: Make the same files build with GCCE.** In the patch, change `include/lang/pp.h`: wrap the `PLATFORM_S60_1X_2X` and `PLATFORM_S60_3X` detections in `#if !defined(REDBOUND_KA3D_POSIX)`, and add `|| defined(REDBOUND_KA3D_POSIX)` to the `PLATFORM_LINUX` condition. Symbian then takes the POSIX/Linux code paths: exceptions on, `gettimeofday` time, no S60 branches. Check this by temporarily adding `#ifndef PLATFORM_LINUX #error` to one KA3D file and building `redbound.pro`, which at this point holds only `ka3d.pri` and a stub `main.cpp` returning 0, with `build_symbian.bat`. Then remove the check. Move any stack buffer over 4 KB in KA3D's loaders to the heap within the same patch.
- [ ] **Step 5: Run the harness.** Run: `build_tests.bat`, then `build-tests\hgr_dump\release\hgr_dump.exe <path to an imported level01.hgr>` (the user's own imported data, e.g. `%APPDATA%\redbound\...` from an old desktop install). Expected: the same node list as the Linux build of 1.2.0. Without data, the run is skipped; report that explicitly.
- [ ] **Step 6: Run** `build_symbian.bat`. Expected: `=== Build OK ===` (the stub app links all of KA3D).
- [ ] **Step 7: Commit:** `git commit -m "KA3D builds with GCCE and MinGW 4.4 (patch 0002), hgr-dump in the qmake harness"`

---

### Task 3: C++03 conversion of `port/game`, `port/render/gles2`, `port/ui`, `port/overlay/{Config,I18n}`

**Files:**
- Modify: `port/game/{SceneWorld,BallController}.*`, `port/render/gles2/{GLES2,EffectParser,WaterReflection,ImageLoader}.*`, `port/ui/Ui.*`, `port/overlay/{Config,I18n}.*`
- Create: `redbound_core.pri` (all of the above plus `game/src/*.cpp`, `ka3d.pri`, `third_party/pvrtc`, `third_party/stb` include path, `third_party/dr_libs` include path)

**Interfaces:**
- Consumes: Task 1's game types, Task 2's `ka3d.pri`.
- Produces: the same class names and public methods as today. Where a public member was `std::function<void()>` (e.g. hooks in `SceneWorld`), it becomes an abstract listener `struct SceneWorldListener { virtual ~SceneWorldListener() {} virtual void onX(...) = 0; }`, with one method per former callback and the same name minus `on`/`On`. The constructor or setter takes a `SceneWorldListener*`. `I18n` drops its SDL file reading and uses `fopen`.

- [ ] **Step 1: Add `redbound_core.pri` to `redbound.pro`** and build with `build_symbian.bat`. Expected: C++11 errors in these files (the failing state).
- [ ] **Step 2: Convert,** following the rules in Task 1, Step 3. GLES2 headers stay `<GLES2/gl2.h>` (the SDK has them in `epoc32/include/GLES2`). Shader sources: keep the `precision mediump float;` lines.
- [ ] **Step 3: Add the converted pieces that build on desktop** (`EffectParser`, `ImageLoader`, `Config`, `I18n`) to the `hgr_dump` link or to a new `tests/test_core_compile` subdir whose `main()` only constructs a `Config` and an `I18n` and returns 0. That makes the desktop harness catch C++11 creeping back in.
- [ ] **Step 4: Run** `build_tests.bat` (all pass) and `build_symbian.bat` (stub app, Build OK).
- [ ] **Step 5: Commit:** `git commit -m "C++03 port layer: scene world, ball controller, GLES2 renderer, 2D UI, config, languages"`

---

### Task 4: Streaming `.deb` import, incremental SHA-256, phone paths

**Files:**
- Create: `third_party/zlib/` (zlib 1.3.1; check the release tarball's SHA-256 against the one published on zlib.net before vendoring), `tests/support/MakeDeb.h`, `tests/support/MakeDeb.cpp`, `tests/test_deb_import/test_deb_import.pro`
- Modify: `port/launcher/DebImport.{h,cpp}`, `port/launcher/Sha256.{h,cpp}`, `port/launcher/Paths.cpp`, `port/launcher/Records.*` (C++03), `port/launcher/tests/test_deb_import.cpp`

**Interfaces:**
- Produces:
  - `class Sha256 { public: Sha256(); void update(const void* data, size_t size); std::string hexDigest(); };` and the existing `std::string sha256Hex(const unsigned char* data, size_t size);`
  - `class DebImportProgress { public: virtual ~DebImportProgress() {} virtual void onFile(const std::string& relativePath, int filesSoFar) = 0; virtual void onBytes(long long done, long long total) {} virtual bool cancelled() { return false; } };`
  - `DebImportResult importDeb(const std::string& debPath, const std::string& destDir, DebImportProgress* progress);` The `DebImportResult` fields stay as today (`ok`, `error`, `files`, `sha256`, `knownVersion`).
  - `bool gameDataPresent(const std::string& dir);` (unchanged)
  - `std::vector<std::string> findDebCandidates();` (new, in `DebImport`). It lists `*.deb` (case-insensitive) in `X:/`, `X:/Download/`, `X:/Downloads/`, `X:/Redbound/` and `X:/Others/` for X in `F:`, `E:` and `C:/Data`, in that order (Symbian), or in `/home/user/MyDocs` and `/home/user/MyDocs/Downloads` (Harmattan), with files whose name contains `ounce` first.
  - `std::string userDataDir();` → per Decision 12 on Symbian. `userConfigDir()` returns the same directory. `picturesDir()` → `<data>/screenshots`.
  - `bool writeTestDeb(const std::string& path, const std::vector<std::pair<std::string, std::string> >& files);` (tests/support). It writes `debian-binary`, `control.tar.gz` and `data.tar.gz`, using a GNU `././@LongLink` `L` entry for names over 100 characters, the way dpkg-deb does.

- [ ] **Step 1: Write the failing tests** in `test_deb_import.cpp`, replacing the `dpkg-deb`/`system("rm -rf")` setup with `writeTestDeb` and `QDir`-free C file calls (`remove`, `mkdir`). Keep the existing checks (SHA-256 test vectors, 4 files imported, `gameDataPresent`, the long name, a non-matching hash means `!knownVersion`) and add:
  - `incremental_sha256_matches_one_shot`: `Sha256` fed "a million a's" in 997-byte chunks gives `cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0`.
  - `large_member_streams`: a 6 MB `opt/bounce/data/resources/models/big.bin` of pattern bytes (`i * 31 % 251`) is imported byte-exact.
  - `truncated_deb_fails_cleanly`: the same `.deb` cut to 60 % of its size gives `r.ok == false`, a non-empty `r.error`, `gameDataPresent(dest) == false`, and `dest` no longer exists.
  - `cancel_stops_import`: a `DebImportProgress` whose `cancelled()` returns true after the 2nd file gives `r.ok == false`, `r.error == "cancelled"`, and `dest` no longer exists.
  - `progress_reports_every_file`: `onFile` is called 4 times with `filesSoFar` 1..4.
- [ ] **Step 2: Run** `build_tests.bat`. Expected: `test_deb_import` fails to compile (`Sha256`, `DebImportProgress`, `writeTestDeb` are undefined).
- [ ] **Step 3: Implement.** `importDeb` reads the `ar` headers with `fread`, hashes every byte it reads (including members it skips) into one `Sha256`, inflates `data.tar.gz` through `inflateInit2(16+MAX_WBITS)` with 64 KB heap buffers, and parses tar headers as a state machine (header → longlink name → file body → padding), writing bodies straight to `fopen`'d files. Only paths under `opt/bounce/data/` are imported, as today. It imports into `destDir + ".partial"`, then renames to `destDir` (and removes an old `destDir` first). On any failure or cancel it removes `.partial`. Peak heap use stays under 512 KB plus one tar header. A `.deb` member that is `data.tar.xz` or `.lzma` gives the error `"unsupported compression"`.
- [ ] **Step 4: Run** `build_tests.bat`. Expected: every check passes.
- [ ] **Step 5: Commit:** `git commit -m "Streaming .deb import with incremental SHA-256, vendored zlib, phone data paths"`

---

### Task 5: Platform layer and SDL-free app loop

**Files:**
- Create: `port/platform/Input.h`, `port/platform/Platform.{h,cpp}`, `port/platform/GameWidget.{h,cpp}`
- Modify: `app/main.cpp`, `app/AppContext.h`, `app/LevelSession.{h,cpp}`, `app/LevelMenu.{h,cpp}`, `app/Log.cpp`, `app/LaunchOptions.cpp`, plus the other `app/*.cpp` files (C++03)
- Delete: `app/Devices.{h,cpp}`, `port/overlay/{Overlay,UpdateCheck,AndroidBridge}.*`, `port/overlay/Icons.h`

**Interfaces:**
- Produces (`port/platform/Input.h`):

```cpp
namespace redbound {
enum Key { KEY_NONE, KEY_UP, KEY_DOWN, KEY_LEFT, KEY_RIGHT, KEY_SELECT, KEY_SPACE, KEY_BACK, KEY_MENU,
           KEY_W, KEY_A, KEY_S, KEY_D, KEY_P, KEY_R, KEY_0, KEY_1, KEY_2, KEY_3, KEY_4, KEY_5, KEY_6, KEY_7,
           KEY_8, KEY_9, KEY_TAB, KEY_F3, KEY_F4, KEY_F5, KEY_F12, KEY_COUNT };
struct InputEvent {
    enum Type { KEY_PRESS, KEY_RELEASE, TOUCH_BEGIN, TOUCH_MOVE, TOUCH_END, FOCUS_LOST, FOCUS_GAINED, RESIZE, QUIT };
    Type type; Key key; bool repeat; int finger; float x, y; unsigned int timeMs;  // x, y in pixels of the GL surface
};
}
```

- Produces (`Platform`): `static Platform& instance();` `void attach(GameWidget* w);` `unsigned int ticksMs() const;` `void pollEvents(std::vector<InputEvent>& out);` `bool keyDown(Key k) const;` `void swapBuffers();` `int width() const;` `int height() const;` `bool isActive() const;` `void setTiltEnabled(bool on);` `bool readTilt(float g[3]) const;` (m/s², axes remapped to SDL's landscape convention per Task 0's FINDINGS, so `PlayerInput::readTilt` keeps its maths) `void vibrate(float strength, int ms);` `void setScreenSaverInhibited(bool on);`. `Platform.h` includes no Qt header and only forward-declares `class GameWidget;`, so Task 6 can link `PlayerInput` against a fake `Platform` in the desktop tests. Qt types stay in `Platform.cpp` behind a private `struct Impl`.
- `GameWidget : public QGLWidget` turns `QTouchEvent` points (finger = `QTouchEvent::TouchPoint::id()`), mouse events when no touch events come (finger 0), `QKeyEvent` (Qt::Key → `Key`; Symbian: `Qt::Key_Context1` → `KEY_MENU`, `Qt::Key_Select` → `KEY_SELECT`, `Qt::Key_Backspace`/`Key_Escape` → `KEY_BACK`), `focusOutEvent`/`QEvent::WindowDeactivate` (→ `FOCUS_LOST`), `resizeGL` (→ `RESIZE`) and `closeEvent` (→ `QUIT`) into the queue. `paintGL` is empty and auto buffer swap is off.
- `AppContext` becomes `{ Platform* platform; int width; int height; }`, with a constructor that sets them. The overlay pointer goes.
- `Log`: `Log::init(const std::string& dir)` replaces the pipe-and-thread design with `freopen(<dir>/redbound.log, "w", stdout)`, `dup2(fileno(stdout), 2)`, line buffering, and a `qInstallMsgHandler` that writes to the same file. It still rotates the previous run to `redbound.previous.log` and still prints the version, platform (`Symbian`, `Qt <qVersion()>`) and date first.
- Screen saver: on Symbian, `User::ResetInactivityTime()` from a 5 s `QTimer` while a level runs (`QSystemScreenSaver` is not in QtSystemInfo 1.2's Symbian build for apps without capabilities; check, and if it is, use it).

- [ ] **Step 1: Write `Input.h`, `Platform`, `GameWidget`** with the interfaces above, using the patterns proven in Task 0.
- [ ] **Step 2: Replace SDL in `app/`.** `SDL_PollEvent` loops become `pollEvents` plus a switch on `InputEvent::Type`. `SDL_GetTicks` becomes `ticksMs`. `SDL_GetKeyboardState` becomes `keyDown`. `SDL_GL_SwapWindow` becomes `swapBuffers`. Window events become `RESIZE`/`FOCUS_LOST`. Remove every Overlay call (Decision 6). The port menu key (Esc/Back) does nothing in Phase 1. The pause menu (P, `KEY_MENU`, top left corner) stays.
- [ ] **Step 3: Write `main.cpp`:** `QApplication app(argc, argv)`, `Log::init(userDataDir())`, `Config::get().load()`. If `!gameDataPresent(...)`, show `ImportPage` and run `app.exec()` until it emits `finished(bool ok)` (Task 8; until then, log "Import: no data" and quit). Then create `GameWidget`, `showFullScreen()`, `Platform::instance().attach(w)`, wait for the first `RESIZE`, and run the `LevelSession` chain as today. `--play`/`--menu` stay for argv, which is useful in the desktop harness and on Harmattan.
- [ ] **Step 4: Add everything to `redbound.pro`:** `QT += opengl`, the mobility lines, `symbian:LIBS += -llibGLESv2 -llibEGL -lhal -leuser` (as Task 0 needed), the icon, the pkg vendor info (`symbian:vendorinfo` with `%{"Redbound"}` / `:"Redbound"`).
- [ ] **Step 5: Build** with `build_symbian.bat`. Expected: Build OK.
- [ ] **Step 6: Device check** (with data copied by hand into the data directory, `F:/Redbound/` (or `E:`/`C:/Data` per Decision 12) from a desktop import; the user does the copy). Level 1 loads and renders at the phone's resolution, touch moves the ball, the pause menu opens from the top left corner, and `redbound.log` shows the load sequence with no `Throwable`. Sound is still silent (Task 7).
- [ ] **Step 7: Commit:** `git commit -m "Qt platform layer (QGLWidget, input queue, clock) replaces SDL; Symbian app builds"`

---

### Task 6: Input on the phone: touch schemes, keypad/QWERTY, tilt, vibration

**Files:**
- Modify: `app/PlayerInput.{h,cpp}`, `port/game/BallController.cpp` (vibration call sites), `app/LevelSession.cpp`

**Interfaces:**
- Consumes: `InputEvent`, `Platform::keyDown`, `readTilt`, `vibrate`.
- Produces: `void PlayerInput::handleTouch(const InputEvent& e, int width, int height);` replaces the `SDL_Event` version. `Finger::id` becomes `int`. `Uint32` becomes `unsigned int`. `Device` becomes `struct Device { enum Type { None, Keyboard, Touch, Tilt }; };` (Mouse and Controller removed).

**Already done in Task 5** (the app could not build without it, and Task 5's device check needed touch): the whole `PlayerInput` port of Step 3 except the vibration call sites. That covers the interface above, the keys 8/2/4/6/5/0, the arrows, WASD, Space and `KEY_SELECT`, no controller paths, `FOCUS_LOST` → `resetTouch()`, tilt through `Platform::readTilt` and `PlayerInput::requestRecalibration()`. `SceneWorld`'s `pressure` goes to `Platform::vibrate(0.6, 30-250 ms)` from `LevelSession`, as `Devices::rumble` did. Confirmed on the 808 (modern scheme): touch moves the ball and a double tap jumps. What is left: the tests (Steps 1, 2 and 4), the `vibrate(x, 60)` call sites, and the device check of the other schemes, keys, tilt and vibration (Step 5). Step 2's RED now fails on the missing `FakePlatform`/test target, not on the `handleTouch` signature.

- [x] **Step 1: Write the failing test** `tests/test_player_input` (desktop, links `PlayerInput.cpp` with a fake `Platform` in `tests/support/FakePlatform.cpp` that implements the same header with settable keys, ticks and tilt):
  - `double_tap_jumps`: TOUCH_BEGIN/END at (400,240), then again 150 ms later, gives `update(...).jump == true` within the next 3 updates.
  - `focus_lost_releases_fingers`: TOUCH_BEGIN finger 0 at (100,300), TOUCH_MOVE to (200,300), then `FOCUS_LOST`, gives `update().moveX == 0 && moveY == 0` (no stuck finger, Review Focus 4).
  - `keypad_8_moves_forward`: `keyDown(KEY_8)` gives `forward > 0`, and `takeDeviceChange()` reports `Device::Keyboard`.
  - `tilt_right_moves_right`: fake tilt `{2.0, 0, 9.6}` after a neutral `{0, 0, 9.8}` with the accelerometer scheme gives `moveX > 0` (axis convention as remapped by `Platform::readTilt`).
- [x] **Step 2: Run** `build_tests.bat`. Expected: compile failure on `handleTouch(const InputEvent&...)`.
- [x] **Step 3: Port `PlayerInput`** (done in Task 5, except the `vibrate(x, 60)` call sites). Map 8/2/4/6/5/0, arrows/WASD/Space and `KEY_SELECT` (the d-pad centre on phones that have one) as today. Drop the controller paths. `FOCUS_LOST` calls `resetTouch()`. `Devices::rumble(x)` call sites become `Platform::instance().vibrate(x, 60)`. Tilt reads `Platform::readTilt`, and `Devices::requestRecalibration` moves into `PlayerInput` (`requestRecalibration()`).
- [x] **Step 4: Run** `build_tests.bat`. Expected: all pass.
- [ ] **Step 5: Device check:** both touch schemes from `config.ini` (`controls.touchScheme=modern|classic|accelerometer`), keypad on a phone with keys (E6/E7/C6-01, if available), tilt plus shake-jump, and vibration on landing hard.
- [x] **Step 6: Commit:** `git commit -m "Touch, keypad, tilt and vibration through the Qt platform layer"`

---

### Task 7: Audio: QAudioOutput effects mixer + QMediaPlayer music

**Files:**
- Create: `port/audio/MixerDevice.{h,cpp}`
- Modify: `port/audio/Audio.{h,cpp}`, `app/AmbientSounds.cpp` (C++03 only)

**Interfaces:**
- Consumes: none new.
- Produces: the same public `Audio` API as today (`init`, `play`, `stop`, `stopVoice`, `isPlaying`, `setVoiceVolume`, `playMusic`, `stopMusic`, the gain, mute and pause setters, `ok`). `Clip`s are `QSharedPointer<Clip>`. `std::mutex` becomes `QMutex` and the atomics become plain members guarded by it. `class MixerDevice : public QIODevice { qint64 readData(char*, qint64); qint64 writeData(const char*, qint64) { return 0; } }` calls `Audio::mix`. The output format is 44100 Hz, 2 channels, 16-bit signed LE, the format `mix()` produces today. `setBufferSize` is at least 250 ms (or Task 0's measured value, if larger). Music is a `QMediaPlayer` on the file path, with volume `master*music*0-100`, looping by restarting on `EndOfMedia`, paused in `setPaused(true)`. Effects stay WAV and MP3 decoded once with dr_wav/dr_mp3 (they are short), resampled to 44100 Hz as today.

- [ ] **Step 1: Write the failing test** `tests/test_audio_mix` (desktop, `QT += core`, links `Audio.cpp` with `REDBOUND_AUDIO_NO_DEVICE` defined so `init` skips `QAudioOutput`/`QMediaPlayer`):
  - `mix_sums_and_clips`: two looping voices of constant 20000 give output samples of 32767, not wrapped negative.
  - `paused_outputs_silence`: `setPaused(true)` then `mix(…, 256)` gives all zeros.
  - `sounds_mute_keeps_music_gain_separate`: `setSoundsMuted(true)` with one effect voice gives zeros.
  - `one_shot_voice_ends`: a 100-frame clip played once means `isPlaying(id)` is false after mixing 200 frames.
  (`mix` becomes public for the test under `REDBOUND_AUDIO_NO_DEVICE`, or the test is a friend; pick one.)
- [ ] **Step 2: Run** `build_tests.bat`. Expected: compile failure (no `REDBOUND_AUDIO_NO_DEVICE` path yet, SDL includes).
- [ ] **Step 3: Implement** as above, and log `Audio: output <rate> Hz, buffer <n> bytes, state <QAudio::State>` plus every `QMediaPlayer` error.
- [ ] **Step 4: Run** `build_tests.bat`. Expected: all pass.
- [ ] **Step 5: Device check:** level 1 music loops, ambient emitters fade with distance, jump and impact sounds play without crackling, music and effects pause while the pause menu is open (as on 1.2.0), and nothing stutters forever after a level loads (Review Focus 5).
- [ ] **Step 6: Commit:** `git commit -m "Audio on Qt: QAudioOutput effects mixer and QMediaPlayer music"`

---

### Task 8: Import screen

**Files:**
- Create: `port/platform/ImportPage.{h,cpp}`
- Modify: `app/main.cpp`, `assets/lang/*.lang` (new keys, English and Spanish written; the others fall back to English as today)

**Interfaces:**
- Consumes: `findDebCandidates()`, `importDeb(…, DebImportProgress*)`, `userDataDir()`, `I18n`.
- Produces: `class ImportPage : public QWidget { Q_OBJECT ... signals: void finished(bool imported); }`. Inside it, `class ImportWorker : public QThread` (overrides `run()`, implements `DebImportProgress`, emits `progress(int files, int percent)` and `done(bool ok, QString error, bool knownVersion)` through queued connections).
- Layout: the title text "Redbound", one paragraph explaining that the original `Bounce_Evolution.deb` is needed (no game data included), a list of found candidates (`QListWidget`, touch-sized rows of at least 48 px), the buttons "Import", "Choose file…" (`QFileDialog::getOpenFileName(this, title, "F:/", "*.deb")`), "Search again" and "Quit", a `QProgressBar`, and a status label. For a hash that is not in `supportedPackageHashes()`, show a `QMessageBox::question` before keeping the data, worded like the 1.2.0 warning. Full screen, `WA_LockLandscapeOrientation` on Symbian. A finished import emits `finished(true)`. Quit emits `finished(false)`.
- New `.lang` keys: `import.title`, `import.explain`, `import.found`, `import.none`, `import.choose`, `import.search`, `import.start`, `import.progress` (`{n}` files), `import.unknown_version`, `import.failed` (`{error}`), `import.quit`.

- [ ] **Step 1: Implement** `ImportPage` and `ImportWorker` and hook them into `main.cpp` (Task 5, Step 3). The worker never touches widgets. Cancel = Quit while importing sets the flag that `cancelled()` reads, waits for the thread, then emits `finished(false)`.
- [ ] **Step 2: Build** with `build_symbian.bat`. Expected: Build OK.
- [ ] **Step 3: Device check:** delete the data directory (`F:/Redbound`), put `Bounce_Evolution.deb` in `F:/Download/`, and start the app. The candidate is listed. Import shows progress, the UI stays responsive (no "application not responding"), and level 1 starts after it. Then repeat with a truncated copy of the `.deb`: there is an error message, no `F:/Redbound/data`, and the app is still usable (Review Focus 3). Try "Choose file…" too.
- [ ] **Step 4: Commit:** `git commit -m "Import screen: finds the .deb, imports it in a thread with progress"`

---

### Task 9: Graphics memory and performance on Symbian GPUs

**Files:**
- Modify: `port/render/gles2/GLES2.cpp`, `port/render/gles2/ImageLoader.cpp`, `port/overlay/Config.cpp` (defaults), `docs/port-menu.md` (config keys)

**Interfaces:**
- Produces: config keys `graphics.textureFormat` (`16bit` default, `32bit`), `graphics.textureScale` (`1`, `2` = half resolution; default `1`, and `2` automatically when `GL_MAX_TEXTURE_SIZE < 2048` or after a `GL_OUT_OF_MEMORY`), `graphics.fpsLimit` (default `30`; `0` = no limit), `graphics.waterReflection` (default `0` on Symbian), and the log line `GL: texture <name> <w>x<h> <format> <bytes>` plus a running total `GL: textures total <MB> MB`.
- Function: `void convertRgba8ToRgb565(const unsigned char* src, int pixels, unsigned short* dst);` and `void convertRgba8ToRgba4444(...)` in `ImageLoader`. Opaque textures use 565, textures with alpha use 4444. PVRTC is always decoded on the CPU (Broadcom VideoCore GPUs have no PVRTC). Log `GL_EXTENSIONS` once at start.

Task 5 device run (808): level 1 runs, but slowly. Measure here first (the `Perf:` line from Step 5) before deciding what to cut.

- [ ] **Step 1: Write the failing test** `tests/test_image_convert`: the pixel (255,0,0,255) becomes `0xF800` in 565, (0,255,0,255) becomes `0x07E0`, (255,255,255,0) becomes `0xFFF0` in 4444, and `textureScale 2` on a 4x4 image gives a 2x2 box-filtered image whose top-left pixel is the average of the source 2x2.
- [ ] **Step 2: Run** `build_tests.bat`. Expected: compile failure.
- [ ] **Step 3: Implement** the conversions, the scale, the upload path picking `GL_UNSIGNED_SHORT_5_6_5`/`GL_UNSIGNED_SHORT_4_4_4_4`, the logging, the fps limit (sleep the rest of the frame with `usleep`, which Open C provides on Symbian, after `pollEvents`), and the defaults.
- [ ] **Step 4: Run** `build_tests.bat`. Expected: all pass.
- [ ] **Step 5: Device check** (if possible, on a 32 MB-graphics-memory phone (N8/E7/C7) and on the 808/701): both levels load, the texture total is in the log, there is no black or white texture, and the frame rate is in the log (add `Perf: <fps> fps, frame <ms> ms` every 5 s). Note the numbers in the commit message.
- [ ] **Step 6: Commit:** `git commit -m "16-bit textures, optional half resolution, fps limit and texture memory logging for Symbian GPUs"`

---

### Task 10: Symbian lifecycle: background, foreground, GOOM, exit

**Files:**
- Modify: `port/platform/{Platform,GameWidget}.cpp`, `app/LevelSession.cpp`, `app/main.cpp`

**Interfaces:**
- Consumes: `FOCUS_LOST`/`FOCUS_GAINED`, `Platform::isActive()`.
- Produces: while inactive, `LevelSession` doesn't render or swap. It calls `pollEvents` and then waits about 100 ms per loop through `processEvents(QEventLoop::WaitForMoreEvents)` with a 100 ms timer, opens the original pause menu, and sets `Audio::setPaused(true)` (as 1.2.0 already does on focus loss). If the GL context was lost (the first `glGetError()` after returning reports `GL_CONTEXT_LOST`, `isValid()` is false, or `eglGetCurrentContext()` is 0), the level reloads from the start with the log line `GL: context lost, reloading level` instead of crashing. The red End key or a task-switcher close gives `QUIT`, and the session ends cleanly: the audio stops, the config is saved, the log is flushed.

- Known bug from Task 5 (808): the pause menu's task-switcher button (`MenuAction::Minimize` → `Platform::minimize()` → `QWidget::showMinimized()`) brings up the applications menu, but the game still acts as if it is in the foreground (no `FOCUS_LOST`). Fix it here: send the app to the background properly (for example `TApaTask::SendToBackground()` on Symbian) and make sure the game pauses as with the menu key.

- [ ] **Step 1: Implement** as above.
- [ ] **Step 2: Build** with `build_symbian.bat`.
- [ ] **Step 3: Device check list** (Review Focus 1), plus the task-switcher button: (a) the menu key mid-level, then return: paused, with the image or a reload; (b) a phone call mid-level (or an alarm); (c) open the camera app, then return, to put pressure on graphics memory; (d) close from the task switcher; (e) the End key; (f) leave it 5 minutes in the background. Each must end with no panic note and a clean log.
- [ ] **Step 4: Commit:** `git commit -m "Background and foreground handling on Symbian: pause, no rendering while hidden, reload after a lost GL context"`

---

### Task 11: Packaging, cleanup, documentation

**Files:**
- Create: `platforms/symbian/icon.svg` (SVG Tiny 1.2, made from `assets/icons/icon.svg`), `build_symbian.bat` (final)
- Modify: `redbound.pro` (`DEPLOYMENT` of `assets/lang` into the install drive's `private/E5B0D3A1/lang`, with `I18n` looking there first; the icon; `symbian:DEPLOYMENT.display_name = Redbound`), `README.md`, `docs/building.md`, `docs/architecture.md`, `docs/controls.md`, `.gitignore`, `CONTRIBUTING.md` (C++03 and Qt 4.7 rules)
- Delete: `spikes/`, every `CMakeLists.txt`, `cmake/`, `platforms/android`, `platforms/linux`, `scripts/{setup-sdl2,setup-windows,package-linux,package-windows}.sh`, `third_party/imgui`, `third_party/gamecontrollerdb`

**Interfaces:**
- Produces: `build_symbian.bat [release|debug] [unsigned]` produces `redbound-1.2.0-symbian.sis` (self-signed) or `redbound-1.2.0-symbian-unsigned.sis`.

- [ ] **Step 1: Write the final `build_symbian.bat`,** based on Symbisend's, with the `unsigned` switch (`QT_SIS_OPTIONS=-o`) and the output renaming.
- [ ] **Step 2: Delete the dropped platforms and files** listed above. Run `grep -rn "SDL\|ImGui\|ANDROID\|_WIN32" app port game` and expect nothing (except `_WIN32` inside third_party).
- [ ] **Step 3: Update the docs.** In `README.md`: a Symbian platform row and requirements (Symbian^3 with Qt 4.7.4+ and QtMobility 1.2, i.e. Anna/Belle, or Symbian^3 with the Qt 4.7.4 runtime installed), installation of the `.sis`, where to put the `.deb`, the data location, and "Phase 1: no port menu, settings in `F:/Redbound/config.ini` (or `E:`/`C:/Data`)". `docs/building.md`: the Qt SDK path, `setup-ka3d.sh` from Git Bash, `build_tests.bat`, `build_symbian.bat`, the in-source rule, the `.pro` editing rule. `docs/architecture.md`: the new `port/platform` layer, the loop pumping `processEvents`, audio. `.gitignore`: the qmake/sbsv2 outputs from Global Constraints, `build-tests/`.
- [ ] **Step 4: Run** `build_tests.bat` (all pass) and `build_symbian.bat` (Build OK, `.sis` present), then do a full playthrough on the device: import, demo, level 1 with all 14 apples, results, level 2, the records save and are shown after a restart.
- [ ] **Step 5: Commit:** `git commit -m "Symbian release packaging; remove SDL, ImGui, CMake and the old platforms; docs for the Symbian build"`

---

## Phase 2 (its own plan, written after Phase 1 is on the device): port menu in Qt Quick

Planned and built from `2026-12-14-symbian-port-menu.md`, which replaces this outline where they differ (the menu
opens from a gear on the pause screen, for example). Original outline:

- `qml/symbian/PortMenu.qml` and its pages (Game, Controls, Graphics, Audio, Improvements, Language, About), using `com.nokia.symbian 1.1`, compiled in through `qml.qrc`. `PortMenuView : QDeclarativeView`, with a C++ `ConfigModel` and `I18n` exposed as context properties. A `docs/qml-api.md` contract, as in Symbisend.
- Open it with Esc/Back, `KEY_MENU` held for 1 s, or a three-finger tap. The game pauses. Then either hide the `GameWidget` and show the view in the same top-level `QStackedWidget`, or put the view over it. Decide with a spike that checks whether hiding the `QGLWidget` loses the context or graphics memory on the N8.
- Settings apply live: audio gains, touch scheme, tilt recalibration, texture options (on the next level load), level sections, language (`.lang`).
- The About page keeps the AI disclosure text from the 1.2.0 About screen.
- Optional: `QFileDialog`-based re-import, clearing records, a screenshot (to `<data>/screenshots`).

## Phase 3 (its own plan): MeeGo Harmattan (N9/N950)

Outline only:

- Madde target `harmattan_10.2011.34-1_rt1.2` (`C:\QtSDK\Madde`). Build with `mad qmake && mad make && mad dpkg-buildpackage`, through a `build_harmattan.bat`. `qtc_packaging/debian_harmattan/` with control, rules, an Aegis manifest (no tokens expected; check that the accelerometer needs none), a `.desktop` file, and an 80x80 icon.
- `#ifdef MEEGO_EDITION_HARMATTAN`: paths in `/home/user/MyDocs/Redbound`, `.deb` search in `MyDocs` and `MyDocs/Downloads`, fullscreen at 854x480 landscape (native), swipe-to-background as `FOCUS_LOST`, `applauncherd` not used (it's a GL app), pause on `QEvent::WindowDeactivate`, and display blanking pause through the `QmSystem` `QmDisplayState` (`setBlankingPause`).
- The import page and the port menu: a separate `qml/harmattan/` tree using `com.nokia.meego 1.0` (Symbisend audit option A). The QWidget import page works as it is but is small for touch, so the Harmattan menu work in Phase 2 should also cover the import page.
- Check on the device: GLES2 via QGLWidget (SGX530, PVRTC available, so `graphics.textureFormat=32bit` may be the default there), PulseAudio latency with `QAudioOutput`, and `QMediaPlayer` MP3 through GStreamer.

---

## Execution notes for the next session

- Read this file, then `~/Documents/Symbisend/CLAUDE.md` (build gotchas) and `docs/architecture.md`.
- `build_symbian.bat` needs `C:\QtSDK\Symbian\SDKs\Symbian3Qt474\env.bat`. Run it from PowerShell/cmd, not Git Bash. `setup-ka3d.sh` runs from Git Bash.
- Every device check is done by the user on real hardware. Hand over the `.sis` path and a short list of what to look at in `redbound.log` (in `F:/Redbound`, else `E:/Redbound`, else `C:/Data/Redbound`). Never claim a device result that wasn't reported back.
- Tasks 0 → 1 → 2 → 3 → 4 are sequential. 6, 7 and 8 can be done in any order after 5. 9 and 10 come after 5. 11 is last.
