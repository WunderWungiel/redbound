# Redbound for Symbian, Phase 2: Port Menu in Qt Quick — Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Bring back the port menu on Symbian as a Qt Quick 1.1 page built with Qt Quick Components for Symbian, opened from the original pause screen, with every `config.ini` setting editable in game. Also move the import screen to the same QML engine, so Harmattan (Phase 3) only has to swap the QML tree.

**Architecture:** One `QDeclarativeView` (owned by `PortMenuHost`) is shown over the game while the game loop is blocked in a nested `QEventLoop`, the same way `runImportPage()` blocks in `main.cpp` today. No GL drawing happens while the view is up. The QML sees only three C++ objects: `config` (`ConfigModel`), `i18n` (`I18nModel`) and `portMenu` (`PortMenuApi`), plus `importer` (`ImportModel`) on the import screen. None of them touch GL. When the menu closes, `LevelSession` reads a `PortMenuResult` and applies what changed. A lost GL context goes through the existing reload path (`SessionResult::reload`).

**Tech Stack:** Qt 4.7.4 for Symbian (`C:\QtSDK\Symbian\SDKs\Symbian3Qt474`, GCCE 4.4.1), QtDeclarative (Qt Quick 1.1), Qt Quick Components for Symbian 1.1 (`com.nokia.symbian 1.1`, package UID `0x200346DE`, added to the `.pkg` by `CONFIG += qt-components`). Desktop tests: Qt 4.8.1 MinGW (`build_tests.bat`). QML load check: the Qt Simulator's Qt 4.7.4 MinGW (`C:\QtSDK\Simulator\Qt\mingw`, which ships `imports/com/nokia/symbian.1.1`).

**Spec:** No separate spec. The Phase 2 outline in `docs/superpowers/plans/2026-11-27-symbian-port.md` (section "Phase 2"), its Decisions 1–12 and Global Constraints, `docs/port-menu.md` (sections and config keys), and the 1.2.0 port menu on `master` (`port/overlay/Overlay.cpp`) for wording and the About contents. Reference project for the QML conventions: `~/Documents/Symbisend` (`CLAUDE.md`, `docs/qml-api.md`, `Symbisend.pro`).

---

## Decisions (made for this plan; change them here first if you disagree)

1. **The menu opens from a gear on the original pause screen.** While `LevelMenu` is open, `LevelSession` draws a gear icon in the bottom right corner of the screen (the top right corner holds the original exit button), and a tap on it opens the port menu. The pause screen is already reachable by a tap in the top left corner, the menu key and `P`. The Phase 1 outline also listed Esc/Back, holding the menu key and a three-finger tap. All dropped: Symbian^3/Anna/Belle phones are all touch phones, there's no Esc or Back key on them, the menu key sends the app to the task switcher before the app sees a long press, and most of their touch panels report two touch points at most. The original menus stay untouched: the gear is ours, drawn with our own image.
2. **One view, created on first use, kept for the session.** `PortMenuHost` creates the `QDeclarativeView` the first time it is needed and keeps it, so the second opening is fast. Task 0 decided how: `SeparateWindowGameHidden` (the game widget is hidden, the view is shown full screen as its own window) with the default `openvg` graphics system.
3. **The menu blocks the game loop.** `PortMenuHost::exec()` runs a `QEventLoop` until the QML calls `portMenu.close()`, `portMenu.quitGame()` or `portMenu.reimport()`, or the End key / task switcher closes the app. While it runs, nothing is drawn or swapped, and audio stays paused.
4. **Settings are written to `Config` at once and saved when the menu closes.** `LevelSession` applies them on close (Task 3 lists which key applies how). Texture settings and `improvements.visible_sections` apply at the next level start, and the menu says so under those options.
5. **One table of keys, defaults and ranges** (`port/menu/SettingKeys.cpp`). `ConfigModel` takes every default, range and choice list from this table, so the QML never states a default. The defaults are copied from the code that reads them today (Global Constraints).
6. **QML layout: a list of sections, each opening a page** (`PageStackWindow` + `PageStack`), not tabs. Six tabs don't fit 640 px in landscape with "Improvements" in them, and a list is the usual Symbian pattern. Sections: Game, Controls, Graphics, Audio, Improvements, About (the 1.2.0 tabs; language stays inside Game, as in 1.2.0). The bottom `ToolBar` holds `toolbar-back` (goes back one page; on the section list it closes the menu, which is "Continue").
7. **QML lives in `qml/symbian/`**, compiled in through `qml.qrc` (Symbisend's pattern). Every new QML or image file goes into `qml.qrc`. `docs/qml-api.md` is the contract between C++ and QML. Phase 3 adds `qml/harmattan/` against the same API.
8. **Text uses the existing `.lang` files** through `I18nModel` (`i18n.t(key) + i18n.rev` in bindings, as in Symbisend, where `rev` is a `QString` that is always `""` so the `+` adds no text). The existing `%s`/`%d` placeholders stay. New keys are written in English and Spanish; French, Italian and Portuguese fall back to English, as in Phase 1.
9. **The import screen moves to QML** (Task 6) and shares the view and engine with the menu. `ImportPage`'s QWidget code is deleted, and `ImportWorker` stays as it is. "Import another .deb" in the Game section ends the session, runs the same import screen, and starts again at the attract menu.
10. **Dropped from 1.2.0's menu, on Symbian:** updates (Phase 1 dropped them), controllers, fullscreen, vsync, resolution, screenshots and notifications. The About page keeps the community links, opened in the phone's browser with `QDesktopServices::openUrl`.

## Global Constraints

- Everything in the Phase 1 plan's Global Constraints still holds: Qt **4.7.4** API only, `SIGNAL()`/`SLOT()`, `-std=gnu++98` with Decision 4's banned list, no stack buffer over 4 KB, in-source Symbian build, one `.pro`/`.pri` entry per line with no literal `\n` (check: `grep -nF '\n' *.pro *.pri tests/*/*.pro`), English log lines with a `Component:` prefix (this plan adds `Menu:`), and drive letters only in `Paths.cpp`.
- `redbound.pro`: `QT += opengl declarative`, `symbian:CONFIG += qt-components`, `RESOURCES += qml.qrc`. `TARGET.CAPABILITY` stays empty.
- QML: `import QtQuick 1.1` and `import com.nokia.symbian 1.1`. Stock theme icons (`toolbar-back`, …) where one fits, as in Symbisend. Landscape only: every `Page` sets `orientationLock: PageOrientation.LockLandscape` (the default, `Automatic`, sets `screen.allowedOrientations = Screen.Default` whenever the page activates, and the whole app, game included, then follows the sensor: Task 0 FINDINGS 6). `qml_check` fails on a `Page` without it.
- No QML file uses a JS default for a setting. Every value comes from `config.value/flag/num`.
- Setting keys, defaults and ranges (Decision 5). Defaults are those the code uses today:

| Key | Default | Range or choices | Applies |
| --- | --- | --- | --- |
| `general.language` | `auto` | `auto` or a code from `assets/lang/languages` | at once |
| `audio.mute`, `audio.music_mute`, `audio.sounds_mute` | `0` | flag | on close |
| `audio.volume`, `audio.music_volume`, `audio.sounds_volume` | `1` | 0 to 1, step 0.05 | on close |
| `controls.touch` | `modern` | `modern`, `classic`, `accelerometer` | on close |
| `controls.camera_sensitivity` | `1` | 0.3 to 3, step 0.1 | read every frame |
| `controls.invert_y` | `0` | flag | read every frame |
| `controls.tilt_sensitivity` | `1` | 0.4 to 2.5, step 0.1 | read every frame |
| `controls.tilt_invert_x`, `controls.tilt_invert_y` | `0` | flag | read every frame |
| `controls.tilt_camera` | `follow` | `follow`, `fixed` | read every frame |
| `controls.vibration` | `1` | flag | read every time |
| `graphics.texture_format` | `16bit` | `16bit`, `32bit` | next level start |
| `graphics.texture_scale` | `1` | `1`, `2` | next level start |
| `graphics.water_reflection` | `0` | flag | on close |
| `graphics.render_scale` | `1` | 0.5 to 1, step 0.05 | read every frame |
| `graphics.fps_limit` | `30` | `0`, `30`, `60` | on close |
| `graphics.show_fps` | `0` | flag | read every frame |
| `improvements.visible_sections` | `1` | flag | next level start |

## Review Focus

1. **The End key or a close from the task switcher while the menu is open.** The app must quit cleanly: the menu closes, the session ends, the config is saved, and the log ends with `App: exit 0`. Pinned in Task 2 (`PortMenuHost::exec` polls `GameWidget::quitQueued()`) and in Task 3's device check (d).
2. **The GL context or textures lost while the menu covers the game** (graphics memory taken by the QML surfaces, or the GL window hidden). The game must resume with correct textures, or reload the level with `GL: context lost, reloading level`, and never show black textures. Pinned by the Task 0 spike's measurements, by `Platform::contextLost()` after every `exec()` in Task 3, and by Task 3's device check (b).
3. **A hand-edited `config.ini` with values out of range or unknown** (`controls.camera_sensitivity=10`, `graphics.fps_limit=45`, `controls.touch=foo`). The menu must show the clamped or default value, never crash, and write only valid values back. Pinned in Task 1 by `out_of_range_values_are_clamped` and `unknown_choice_reads_as_default`.
4. **A language switch while the menu is open, and languages missing keys** (fr/it/pt). Every visible text must change at once, including the toolbar and the open page, and a missing key must show the English text, never the key name. Pinned in Task 1 by `missing_key_falls_back_to_english`, and in Task 2 by `qml_check`'s check that every `i18n.t("…")` key used in `qml/` exists in `en.lang`.
5. **Importing another `.deb` from the menu when it is truncated, or when the user backs out.** The old data must stay and the game must continue at the attract menu. After a successful import the new data is used. Pinned in Task 6 by the device check, and by `importDeb`'s existing `.partial` handling, which leaves the old directory alone until the rename.

---

## File Structure

```
spikes/menuspike/                 NEW (Task 0, deleted in Task 7)  GL + QML window spike
port/menu/SettingKeys.h/.cpp      NEW  the table of keys, defaults, ranges, choices (no Qt)
port/menu/ConfigModel.h/.cpp      NEW  QObject over Config for QML: value/flag/num/set*, rev, changed keys
port/menu/I18nModel.h/.cpp        NEW  QObject over Strings for QML: t, tf, languages, setLanguage, rev
port/menu/PortMenuApi.h/.cpp      NEW  QObject `portMenu`: version, data folder, records, close/quit/reimport/recalibrate/openUrl
port/menu/PortMenuHost.h/.cpp     NEW  owns the QDeclarativeView; exec() for the menu, execImport() for the import screen
port/menu/ImportModel.h/.cpp      NEW (Task 6)  QObject `importer` over ImportWorker
port/platform/ImportPage.h/.cpp   MOD→ImportWorker only (Task 6): the QWidget page is deleted, ImportWorker stays
port/platform/GameWidget.*        MOD  quitQueued(), dropQueuedEvents()
port/ui/Ui.*                      MOD  loadImage/drawImage/imageSize for our own PNGs
app/PortMenuButton.h/.cpp         NEW  the gear on the pause screen: load, draw, hit test
app/LevelSession.*                MOD  opens the menu, applies PortMenuResult, SessionResult::reimport
app/PlayerInput.*                 MOD  reloadScheme()
app/FrameLimiter.*                MOD  setLimit()
app/main.cpp                      MOD  reimport loop; import screen through PortMenuHost
qml/symbian/PortMenu.qml          NEW  PageStackWindow, section list, toolbar
qml/symbian/{GamePage,ControlsPage,GraphicsPage,AudioPage,ImprovementsPage,AboutPage}.qml  NEW
qml/symbian/{SettingSwitch,SettingSlider,SettingChoice,SettingHeading,SettingNote}.qml     NEW  shared rows
qml/symbian/ImportWindow.qml      NEW (Task 6)
qml/symbian/images/               NEW  only icons that have no stock theme icon
qml.qrc                           NEW
assets/ui/settings.png            NEW  48x48 white gear (Material Design "settings", Apache 2.0), deployed to the private dir
assets/lang/{en,es}.lang          MOD  new keys
docs/qml-api.md                   NEW  the C++/QML contract
tests/test_config_model/          NEW  desktop, QtCore
tests/test_i18n_model/            NEW  desktop, QtCore
tests/qml_check/                  NEW  Simulator Qt 4.7.4: loads every QML page, checks i18n keys
check_qml.bat                     NEW  builds and runs tests/qml_check with the Simulator Qt
```

---

### Task 0: Device spike: a Qt Quick Components view over the GL game

**Files:**
- Create: `spikes/menuspike/{menuspike.pro,main.cpp,Menu.qml,menuspike.qrc,build.bat}`

**Interfaces:**
- Produces: a `FINDINGS:` comment at the top of `spikes/menuspike/main.cpp` that answers each question below with the logged numbers, and the choice of `ShowMode` and graphics system that Task 2 uses:
  `enum ShowMode { SeparateWindowGameHidden, SeparateWindowGameShown }` and `graphicsSystem` = `"openvg"` (the Symbian default) or `"raster"`.

The spike answers four questions: (1) Does hiding the `QGLWidget`, or covering it with another top-level window, lose the GL context or the textures on the phone? (2) How long does the view take to show the first time and the second time? (3) Does a `GL_OUT_OF_MEMORY` follow when the view is up while about 24 MB of textures are loaded? (4) Do the Avkon foreground signals the game relies on (`Foreground`) come back in pairs when the view closes?

- [x] **Step 1: Create the branch** `port/symbian-menu` from `port/symbian`.
- [x] **Step 2: Write the spike.** A full-screen landscape `QGLWidget` uploads 24 RGBA textures of 512x512 (24 MB), each a flat colour, and draws them as a grid every frame from a timer. A tap in the top right corner opens a `QDeclarativeView` (`qrc:/Menu.qml`: `PageStackWindow`, a `Page` with a `ListView` of 6 `ListItem`s that each push an empty page, a `ToolBar` with `toolbar-back` that pops or closes). Each opening alternates between the two `ShowMode`s. Build one `.sis` per graphics system: `DEFINES += SPIKE_RASTER` calls `QApplication::setGraphicsSystem("raster")` before `QApplication`. Log to `F:/menuspike.log` (falling back to `E:`, then `C:/Data`) with `Spike:` lines: the mode, the ms from `show()` to the first `QEvent::Paint` of the view, the GL widget's `WindowActivate`/`WindowDeactivate`/`Show`/`Hide` events and the Avkon foreground events (the same `symbianEventFilter` cases as `GameApplication`), and, after the view closes: `context()->isValid()`, `eglGetCurrentContext() != 0`, `glGetError()`, a `glReadPixels` of one drawn texture compared with its colour, and whether uploading 4 MB more texture gives `GL_OUT_OF_MEMORY`.
- [x] **Step 3: Write `build.bat`** from `build_symbian.bat` (project name `menuspike`, unsigned), with an argument `raster` that adds the define.
- [x] **Step 4: Build both.** Run `spikes\menuspike\build.bat` and `spikes\menuspike\build.bat raster`. Expected: `=== Build OK ===` twice, `menuspike.sis` and `menuspike-raster.sis`.
- [x] **Step 5: Device check** (the user does this, on the 808 and, if possible, on a phone with 32 MB of graphics memory such as the N8/E7/C7): open and close the menu 4 times in each build, push and pop a page, and once press the menu key while the view is up and come back. Send back both logs.
- [x] **Step 6: Write `FINDINGS:`** from the logs and pick `ShowMode` and the graphics system: the first combination that keeps the context and the textures and shows in under 1 s on the second opening. If none keeps the context, pick the fastest one; Task 3's reload path then runs on every close, and the FINDINGS say so. Commit: `git commit -m "Spike: Qt Quick Components view over the GL game on Symbian"`

**Outcome (done, commits `7015a2d`, `d899562`; three runs on the 808, no 32 MB phone tested):** `ShowMode` = `SeparateWindowGameHidden`, graphics system = `openvg` (no `setGraphicsSystem` call). Context and textures survive every close; later openings show in 32-76 ms; no `GL_OUT_OF_MEMORY`; the End key with the view up exits cleanly. Opening or closing the view sends **no Avkon foreground event**, only window visibility changes, so `GameWidget` goes inactive while the view is up (FOCUS_LOST, then FOCUS_GAINED after the close): `dropQueuedEvents()` must drop those, and `exec()` must not wait for a foreground event. A `Page` without `orientationLock: PageOrientation.LockLandscape` unlocks rotation for the whole app (see Global Constraints). No `CAknAppUi::SetOrientationL` call is needed. Details: FINDINGS in `spikes/menuspike/main.cpp` (removed in Task 7; see commit `d899562`).

---

### Task 1: Settings and language models for QML

**Files:**
- Create: `port/menu/SettingKeys.{h,cpp}`, `port/menu/ConfigModel.{h,cpp}`, `port/menu/I18nModel.{h,cpp}`
- Create: `tests/test_config_model/{test_config_model.pro,test_config_model.cpp}`, `tests/test_i18n_model/{test_i18n_model.pro,test_i18n_model.cpp}`
- Modify: `tests/tests.pro` (both subdirs), `redbound.pro` (the new sources; they need QtCore and moc, so they don't go in `redbound_core.pri`)

**Interfaces:**
- Consumes: `Config` (`str`, `set`, `save`), `Strings` (`load`, `tr`, `current`, `available`).
- Produces:

```cpp
// port/menu/SettingKeys.h — no Qt
struct SettingKey {
	enum Kind { Flag, Number, Choice };
	const char* key;
	Kind kind;
	const char* def;       // as stored in config.ini
	float min, max, step;  // Number only
	const char* choices;   // Choice only: "|"-separated, e.g. "modern|classic|accelerometer"
};
const SettingKey* findSettingKey(const std::string& key);   // 0 if unknown
const SettingKey* settingKeys(int& count);
```
  Entries: every row of the table in Global Constraints except `general.language`, which `I18nModel` owns.

```cpp
// port/menu/ConfigModel.h
class ConfigModel : public QObject {
	Q_OBJECT
	Q_PROPERTY(int rev READ rev NOTIFY changed)
public:
	explicit ConfigModel(Config& config, QObject* parent = 0);
	Q_INVOKABLE QString value(const QString& key) const; // stored value if valid, else the default
	Q_INVOKABLE bool flag(const QString& key) const;
	Q_INVOKABLE double num(const QString& key) const;
	Q_INVOKABLE double minimum(const QString& key) const;
	Q_INVOKABLE double maximum(const QString& key) const;
	Q_INVOKABLE double step(const QString& key) const;
	Q_INVOKABLE QStringList choices(const QString& key) const;
	Q_INVOKABLE void setValue(const QString& key, const QString& v); // Choice keys; ignores a value not in choices
	Q_INVOKABLE void setFlag(const QString& key, bool on);
	Q_INVOKABLE void setNum(const QString& key, double v);           // clamped, rounded to step
	int rev() const;
	std::vector<std::string> changedKeys() const; // keys whose value differs from when the model was made or last cleared
	void clearChanges();
signals:
	void changed();
};
```
  An unknown key logs `Menu: unknown setting <key>` once, reads as `""`/`false`/`0`, and is never written. A stored value is valid if it parses and is in range or in the choices. A number out of range is clamped; anything else invalid reads as the default.

```cpp
// port/menu/I18nModel.h
class I18nModel : public QObject {
	Q_OBJECT
	Q_PROPERTY(QString rev READ rev NOTIFY revChanged) // always ""
	Q_PROPERTY(QString language READ language NOTIFY revChanged) // "auto" or a code, as stored
public:
	explicit I18nModel(Config& config, QObject* parent = 0);
	Q_INVOKABLE QString t(const QString& key) const;                     // UTF-8 text; "\n" already a line break
	Q_INVOKABLE QString tf(const QString& key, const QString& arg) const; // first %s or %d replaced by arg
	Q_INVOKABLE QVariantList languages() const; // [{code:"auto", name:t("game.language_auto")}, {code, name}, ...] in file order
	Q_INVOKABLE void setLanguage(const QString& code); // unknown code ignored; stores general.language, Strings::load, revChanged
	QString language() const;
	QString rev() const;
signals:
	void revChanged();
};
```

- [ ] **Step 1: Write the failing tests.** `test_config_model` (Qt `core`, links `SettingKeys`, `ConfigModel`, `Config`, `Paths`, with the moc). It uses its own `Config` object filled with `set()` and never calls `save()`:
  - `defaults_come_from_the_table`: on an empty `Config`, `num("graphics.fps_limit")` is 30 and `value("graphics.fps_limit")` is `"30"`. `value("controls.touch")` is `"modern"`, `flag("improvements.visible_sections")` is true, `flag("controls.vibration")` is true, `flag("graphics.water_reflection")` is false, `value("graphics.texture_format")` is `"16bit"`.
  - `out_of_range_values_are_clamped`: stored `controls.camera_sensitivity=10` reads 3. `setNum("audio.volume", 1.7)` stores `"1"`. `setNum("graphics.render_scale", 0.73)` stores `"0.75"`.
  - `unknown_choice_reads_as_default`: stored `controls.touch=foo` reads `"modern"`, stored `graphics.fps_limit=45` reads `"30"`, and `setValue("controls.touch", "foo")` leaves the stored value unchanged.
  - `changes_are_tracked`: after `setFlag("audio.mute", true)` and `setNum("audio.volume", 0.5)`, `changedKeys()` is `{audio.mute, audio.volume}` (sorted). Setting a value back to what it was removes the key. `clearChanges()` empties the list. Each set that changes something emits `changed()` once, and `rev` goes up by 1.
  - `unknown_key_is_never_written`: `setFlag("nope.key", true)` leaves `str("nope.key")` empty.

  `test_i18n_model` (Qt `core`, links `I18nModel`, `I18n`, `Config`, `Paths`, `DEFINES += REDBOUND_LANG_DIR=\\\"$$PWD/../../assets/lang\\\"`):
  - `missing_key_falls_back_to_english`: after `setLanguage("fr")`, the text of a key that is in `en.lang` but not in `fr.lang` (pick one of the `import.*` keys) equals the English one, and `t("no.such.key")` is `"no.such.key"` (the same as `Strings::tr`).
  - `tf_replaces_the_placeholder`: `tf("about.version", "1.2.0")` is `"Version 1.2.0"` in English.
  - `languages_start_with_auto`: the first entry has code `"auto"`, the rest follow `assets/lang/languages`, and each `name` is that file's `language.name`.
  - `set_language_switches_and_emits_rev_changed`: `setLanguage("es")` emits `revChanged` once (and `rev()` stays `""`), `language()` returns `"es"`, `t("button.continue")` is the Spanish text, and `setLanguage("xx")` changes nothing.
- [ ] **Step 2: Run** `build_tests.bat`. Expected: compile failure (no `ConfigModel`, no `I18nModel`).
- [ ] **Step 3: Implement** `SettingKeys`, `ConfigModel` and `I18nModel` as above. Numbers are stored with `Config::setNum` (`%g`). Rounding to the step: `min + round((v - min) / step) * step`, then clamped.
- [ ] **Step 4: Run** `build_tests.bat`. Expected: `=== Tests OK ===`.
- [ ] **Step 5: Commit:** `git commit -m "Port menu models: setting keys table, ConfigModel and I18nModel for QML"`

---

### Task 2: Menu host, QML skeleton, QML load check

**Files:**
- Create: `port/menu/PortMenuApi.{h,cpp}`, `port/menu/PortMenuHost.{h,cpp}`, `qml/symbian/PortMenu.qml`, `qml/symbian/{SettingSwitch,SettingSlider,SettingChoice,SettingHeading,SettingNote}.qml`, `qml.qrc`, `docs/qml-api.md`, `tests/qml_check/{qml_check.pro,qml_check.cpp}`, `check_qml.bat`
- Modify: `redbound.pro` (`QT += declarative`, `symbian:CONFIG += qt-components`, `RESOURCES += qml.qrc`, the new sources), `port/platform/GameWidget.{h,cpp}` (Task 0 chose `openvg`, so `main.cpp` gets no `setGraphicsSystem`)

**Interfaces:**
- Consumes: `ConfigModel`, `I18nModel` (Task 1); `arcadeRecords()`, `arcadeRecordsAreDefault()`, `clearArcadeRecords()`; `defaultGameDir()`, `gameDataPresent()`; `REDBOUND_VERSION`; Task 0's choice: `SeparateWindowGameHidden`, `openvg`.
- Produces:

```cpp
// port/menu/PortMenuApi.h — the `portMenu` context property; no GL, no view
struct PortMenuResult {
	PortMenuResult() : quit(false), reimport(false), recalibrate(false) {}
	bool quit;         // quitGame() or a quit request from Symbian
	bool reimport;     // reimport(): end the session and show the import screen
	bool recalibrate;  // recalibrate() was pressed
	std::vector<std::string> changedKeys; // ConfigModel::changedKeys() at close, plus "general.language" if it changed
};
class PortMenuApi : public QObject {
	Q_OBJECT
	Q_PROPERTY(QString version READ version CONSTANT)
	Q_PROPERTY(QString dataDir READ dataDir CONSTANT)
	Q_PROPERTY(bool dataOk READ dataOk CONSTANT)
	Q_PROPERTY(int recordsRev READ recordsRev NOTIFY recordsChanged)
public:
	Q_INVOKABLE void close();
	Q_INVOKABLE void quitGame();
	Q_INVOKABLE void reimport();
	Q_INVOKABLE void recalibrate();
	Q_INVOKABLE QVariantList records() const;   // level 2 records in metres, best first
	Q_INVOKABLE bool recordsAreDefault() const;
	Q_INVOKABLE void clearRecords();            // clearArcadeRecords(), log "Menu: records cleared", recordsChanged()
	Q_INVOKABLE void openUrl(const QString& url); // QDesktopServices::openUrl, log the URL
	const PortMenuResult& result() const;
	void reset();                               // a fresh result before each exec
signals:
	void closeRequested();                      // close/quitGame/reimport: the host leaves its loop
	void recordsChanged();
};

// port/menu/PortMenuHost.h
class PortMenuHost {
public:
	static PortMenuHost& instance();
	// Shows the menu over the game and blocks until it closes. Audio is the
	// caller's: it stays paused. Saves the config before returning.
	PortMenuResult exec(GameWidget* game);
};
```
  `exec` creates the view on first use (`qrc:/qml/symbian/PortMenu.qml`, `SizeRootObjectToView`, `WA_LockLandscapeOrientation` on Symbian, context properties `config`, `i18n`, `portMenu`), hides the game widget and shows the view full screen (`SeparateWindowGameHidden`, Task 0), calls `clearChanges()` and `reset()`, and runs a `QEventLoop` until `closeRequested()`. A 100 ms `QTimer` checks `game->quitQueued()`, and if it is set the host sets `result.quit` and leaves. Before returning it hides the view, brings the game window back (`showFullScreen()` + `activateWindow()`), calls `game->dropQueuedEvents()`, `Config::get().save()`, and logs `Menu: open` and `Menu: closed after <ms> ms, changed <keys>`.
- `GameWidget`: `bool quitQueued() const` (the existing `m_quitQueued`), and `void dropQueuedEvents()` (clears the queue except `QUIT`, and resets the mouse and touch state, as `FOCUS_LOST` does).
- QML (`docs/qml-api.md` documents all of it, as Symbisend's does): `PortMenu.qml` is a `PageStackWindow` whose first page is a `ListView` of the 6 sections (`tab.*` keys). In this task each section pushes a `Page` with only its title, and the pages come in Tasks 4–5. The toolbar has `toolbar-back`: it pops a page, or calls `portMenu.close()` on the section list. The shared rows (one per file, height at least 56 px, label on the left, control on the right):
  - `SettingSwitch { key; label }` (`Switch` bound to `config.flag(key)`),
  - `SettingSlider { key; label; valueText }` (`Slider` with `minimumValue`/`maximumValue`/`stepSize` from `config`; it writes on `pressedChanged` to false, so a drag doesn't write 30 values),
  - `SettingChoice { key; label; choiceLabels }` (a `SelectionListItem` that opens a `SelectionDialog` of `config.choices(key)`, with the labels given),
  - `SettingHeading { text }` and `SettingNote { text }`.
- `qml_check` (built with the Simulator's Qt 4.7.4, which has `com.nokia.symbian 1.1`): links `ConfigModel`, `I18nModel`, `PortMenuApi`, `SettingKeys`, `Config`, `I18n`, `Paths`, `Records` and `qml.qrc`. It installs a message handler that counts warnings, sets the three context properties on a `QDeclarativeEngine`, creates every `.qml` file listed in `qml.qrc` with `QDeclarativeComponent`, creates `PortMenu.qml` in a hidden `QDeclarativeView`, and pushes each section page. It exits non-zero on any component error or QML warning. It also fails on any `Page {` in a `.qml` under `qml/` whose block doesn't set `orientationLock: PageOrientation.LockLandscape` (Task 0 FINDINGS 6). It also reads every `.qml` under `qml/` for keys (the regex `i18n\.tf?\("([a-z_.]+)"`), and fails on a key that isn't in `assets/lang/en.lang`. So the shared rows take `label` as text, and the caller writes `label: i18n.t("…") + i18n.rev`.

- [ ] **Step 1: Write `qml_check` and `check_qml.bat`** (`PATH=C:\QtSDK\Simulator\Qt\mingw\bin;C:\QtSDK\mingw\bin`, build in `build-qml\`, run the exe, print `=== QML OK ===` or `=== QML FAILED ===`). Add `build-qml/` to `.gitignore`.
- [ ] **Step 2: Run** `check_qml.bat`. Expected: compile failure (no `PortMenuApi`, no `qml.qrc`). If, once those exist, `com.nokia.symbian 1.1` refuses to load outside the Simulator (`module "com.nokia.symbian" is not installed`), stop and report it before going on: the plan then needs another way to check the QML.
- [ ] **Step 3: Implement** `PortMenuApi`, `PortMenuHost`, the `GameWidget` additions, `PortMenu.qml`, the five shared rows, `qml.qrc`, `docs/qml-api.md` and the `redbound.pro` changes.
- [ ] **Step 4: Run** `check_qml.bat` (`=== QML OK ===`), `build_tests.bat` (`=== Tests OK ===`) and `build_symbian.bat` (`=== Build OK ===`). Also check `grep -n "0x200346DE" redbound_template.pkg`: expected one dependency line (added by `qt-components`).
- [ ] **Step 5: Commit:** `git commit -m "Port menu host: QDeclarativeView over the game, section list, setting rows, QML load check"`

---

### Task 3: Opening the menu from the pause screen and applying settings

**Files:**
- Create: `app/PortMenuButton.{h,cpp}`, `assets/ui/settings.png`
- Modify: `port/ui/Ui.{h,cpp}`, `app/LevelSession.{h,cpp}`, `app/PlayerInput.{h,cpp}`, `app/FrameLimiter.{h,cpp}`, `redbound.pro` (deploy `assets/ui/settings.png` to `!:/private/E5B0D3A1/assets/ui`, as the `.lang` files are deployed), `tests/test_player_input/*`, `tests/test_frame_limiter/*`

**Interfaces:**
- Consumes: `PortMenuHost::exec`, `PortMenuResult` (Task 2), `Platform::contextLost()`, the existing reload path (`m_result.reload`).
- Produces:
  - `Ui`: `bool loadImage(const std::string& name, const std::string& pngPath)` (through `ImageLoader`, RGBA, one texture), `void drawImage(const std::string& name, float x, float y, float alpha = 1.f, float scale = 1.f)` (top left anchored, in the 480-high virtual coordinates `drawSprite` uses), `bool imageSize(const std::string& name, int& w, int& h) const`. An image that failed to load draws nothing, and logs `UI: no image <path>` once.
  - `class PortMenuButton { public: void load(Ui& ui); void draw(Ui& ui) const; bool hit(const InputEvent& e, const Ui& ui, int width, int height) const; };`. The image is `<private dir>/assets/ui/settings.png`, found with the same search as the `.lang` files. It's drawn 48 virtual px wide, 12 px from the bottom and right edges, at alpha 0.85. A hit is a `TOUCH_BEGIN` inside that square grown by 12 px on each side.
  - `SessionResult` gains `bool reimport`, default false.
  - `void PlayerInput::reloadScheme()`: reads `touchScheme()` again, calls `resetTouch()`, and calls `setTiltEnabled(scheme == "accelerometer")`, as `PlayerInput.cpp` already does at start.
  - `void FrameLimiter::setLimit(int fps)`. The limiter becomes a `LevelSession` member, so the close handler can reach it.
  - `void LevelSession::openPortMenu()`: logs `Menu: opened from the pause screen`, remembers `m_audio->paused()` and sets it paused, calls `PortMenuHost::instance().exec(widget)` (the session gets the widget through `AppContext`: a new member `GameWidget* widget`, 0 by default, which `main.cpp` sets after making the widget), then `applyPortMenuResult(result)`, restores the paused state the pause menu had, and calls `m_ui->clearCapture()` plus `m_needCapture = true` so the blurred background is captured again.
  - `void LevelSession::applyPortMenuResult(const PortMenuResult& r)`, in this order: `quit` → `m_result.quit = true; m_running = false`. `reimport` → `m_result.reimport = true; m_running = false`. Any `audio.*` key → `applyAudioSettings(*m_audio)`, then `if (!m_menu.volumeOn()) m_audio->setMuted(true)` (the original volume button still mutes). `controls.touch` → `m_input.reloadScheme()`. `graphics.fps_limit` → `m_limiter.setLimit(...)`. `graphics.water_reflection` → `m_water->enabled = …`. `improvements.visible_sections` → `Config::get().applyToEnvironment()`. `recalibrate` → `m_input.requestRecalibration()`. Last of all, `if (m_app.platform->contextLost())` → log `GL: context lost, reloading level`, `m_result.reload = true; m_running = false`.

- [ ] **Step 1: Write the failing tests.** In `test_frame_limiter`, `set_limit_changes_the_frame_time`: a limiter made with 30 that gets `setLimit(60)`, then sees frames that take 0 ms, returns 16 or 17 from `sleepMs` each frame, and after `setLimit(0)` it returns 0. `setLimit` restarts the schedule. In `test_player_input`, `reload_scheme_switches_to_classic`: with `controls.touch=modern`, then `classic` and `reloadScheme()`, a one-finger swipe moves forward (classic), and a finger that was down before the reload is released.
- [ ] **Step 2: Run** `build_tests.bat`. Expected: compile failure (no `setLimit`, no `reloadScheme`).
- [ ] **Step 3: Implement** everything in Interfaces. In `handleEvents`, when `m_menu.isOpen()` and `m_portButton.hit(e, …)`, call `openPortMenu()` and skip the rest of that event, so the original menu never sees that touch. Draw the gear after `m_menu.draw(*m_ui)`, only while the menu is open. `main.cpp` handles `result.reimport` as `quit` for now (Task 6 replaces this).
- [ ] **Step 4: Run** `build_tests.bat` (OK), `check_qml.bat` (OK) and `build_symbian.bat` (Build OK).
- [ ] **Step 5: Device check** (the user, on the 808; the log is in `F:/Redbound/redbound.log`): (a) open the pause screen in level 1, tap the gear: the section list shows; back closes it and the pause screen is still there and still works; (b) open and close the menu 5 times: no black or wrong textures, and `GL: context lost` only if Task 0 found it unavoidable; (c) over USB, set `controls.camera_sensitivity=10` and `graphics.fps_limit=45` in `config.ini`, then start the game and open the menu: the slider shows 3 and the FPS limit shows 30 (Review Focus 3); (d) press the End key while the menu is open: the app exits, and the log ends with `App: exit 0`; (e) send the app to the background with the menu open, come back, and close the menu.
- [ ] **Step 6: Commit:** `git commit -m "Gear on the pause screen opens the port menu; settings apply when it closes"`

---

### Task 4: Settings pages: Controls, Graphics, Audio, Improvements

**Files:**
- Create: `qml/symbian/{ControlsPage,GraphicsPage,AudioPage,ImprovementsPage}.qml`
- Modify: `qml/symbian/PortMenu.qml` (push them), `qml.qrc`, `assets/lang/{en,es}.lang`, `docs/qml-api.md` if a new call is needed (none expected)

**Interfaces:**
- Consumes: the shared rows and `config` (Task 2), `portMenu.recalibrate()`.
- Produces, in this order on each page (the keys are the existing `.lang` keys unless marked *new*):
  - **Controls:** heading `controls.section_touch`: `SettingChoice controls.touch` (`controls.touch_modern`, `controls.touch_classic`, `controls.touch_accelerometer`). Shown only when the value is `accelerometer`: `SettingSlider controls.tilt_sensitivity`, `SettingSwitch controls.tilt_invert_x`, `controls.tilt_invert_y`, `SettingChoice controls.tilt_camera` (`controls.tilt_camera_follow`, `controls.tilt_camera_fixed`), and a `Button controls.calibrate` that calls `portMenu.recalibrate()` and shows an `InfoBanner` with `controls.calibrated`. Then heading `controls.section_camera`: `SettingSlider controls.camera_sensitivity` (value shown as `×1.0`), `SettingSwitch controls.invert_y`. Last, `SettingSwitch controls.vibration`.
  - **Graphics:** heading `graphics.section_performance`: `SettingSlider graphics.render_scale` (shown as a percentage), `SettingChoice graphics.fps_limit` (`graphics.fps_unlimited` for `0`, `30`, `60`, matching `config.choices` order), `SettingSwitch graphics.show_fps`, `SettingSwitch graphics.water_reflection` (*new*: `graphics.water_reflection`). Heading *new* `graphics.section_textures`: `SettingChoice graphics.texture_format` (*new*: `graphics.texture_format`, `graphics.texture_16bit`, `graphics.texture_32bit`), `SettingChoice graphics.texture_scale` (*new*: `graphics.texture_scale`, `graphics.texture_full`, `graphics.texture_half`), and `SettingNote` *new* `graphics.next_level` ("Applies when a level starts").
  - **Audio:** three groups with the headings `audio.section`, `audio.section_music` and `audio.section_sounds`, each a `SettingSwitch` for the mute key (`audio.mute` label) and a `SettingSlider` for the volume key (`audio.volume` label, shown as a percentage). The slider is disabled while its mute is on.
  - **Improvements:** heading `improvements.section`: `SettingSwitch improvements.visible_sections`, then `SettingNote graphics.next_level`.

- [ ] **Step 1: Add the new keys** to `en.lang` and `es.lang`, and write the four pages.
- [ ] **Step 2: Run** `check_qml.bat`. Expected: `=== QML OK ===` (every page loads, and every key exists in `en.lang`).
- [ ] **Step 3: Build** with `build_symbian.bat`. Expected: Build OK.
- [ ] **Step 4: Device check:** change each setting and close the menu. Volumes and mutes are heard at once, the classic scheme works at once, the fps limit shows in the `Perf:` line, water reflection appears on the level 1 water, the texture format shows in the next level's `GL: texture` lines, and `config.ini` contains the values. A drag on a slider writes one value, not one per step (the log `Menu: closed … changed` lists the key once).
- [ ] **Step 5: Commit:** `git commit -m "Port menu: Controls, Graphics, Audio and Improvements pages"`

---

### Task 5: Game and About pages

**Files:**
- Create: `qml/symbian/{GamePage,AboutPage}.qml`
- Modify: `qml/symbian/PortMenu.qml`, `qml.qrc`, `assets/lang/{en,es}.lang`

**Interfaces:**
- Consumes: `portMenu.{dataOk,dataDir,records,recordsAreDefault,clearRecords,recordsRev,reimport,version,openUrl}`, `i18n.{languages,setLanguage,language}`.
- Produces:
  - **Game:** heading `game.section_data`: the text `game.status` with `game.data_ok` or `game.data_missing`, `game.folder` with `portMenu.dataDir`, and a `Button game.import_another` that opens a `QueryDialog` (*new*: `game.reimport_confirm`, "The game closes and the import screen opens. Your current data stays until a new import succeeds.") and calls `portMenu.reimport()` on accept. Heading `game.section_records`: the records as a numbered list in metres (`%d m`), and a `Button game.records_clear` that opens a `QueryDialog` (`game.records_confirm`) and calls `clearRecords()`; it's disabled when `recordsAreDefault()`. The list re-reads on `recordsRev`. Heading `game.section_language`: a `SettingChoice`-style `SelectionListItem` whose dialog lists `i18n.languages()` and calls `i18n.setLanguage(code)`.
  - **About:** the title "Redbound", `i18n.tf("about.version", portMenu.version)`, `about.by` (the AI disclosure from 1.2.0: "By Alox, made with Claude (Anthropic)", unchanged), heading `about.section_community` with four `ListItem`s, each calling `portMenu.openUrl`: Discord `https://discord.gg/WXe65ENvwq`, GitHub `https://github.com/alox-dev/redbound`, YouTube `https://www.youtube.com/@aloxdev`, Ko-fi `https://ko-fi.com/aloxdev`. Then heading `about.section_original` with `about.original` and `about.not_affiliated`, heading `about.libraries` with one line per library actually in the Symbian build (KA3D, zlib, dr_wav, dr_mp3, stb_image, the PVRTC decompressor, Qt 4.7, QtMobility 1.2, Qt Quick Components), and `about.license`. No brand icons: text items only (the Font Awesome icons were for ImGui).

- [ ] **Step 1: Add the new keys** to `en.lang` and `es.lang`, and write both pages.
- [ ] **Step 2: Run** `check_qml.bat`. Expected: `=== QML OK ===`.
- [ ] **Step 3: Build** with `build_symbian.bat`. Expected: Build OK.
- [ ] **Step 4: Device check:** switch the language to Spanish with the menu open: the open page, the section list and the toolbar change at once (Review Focus 4). Switch to French: the texts missing from `fr.lang` show in English. Clear the records: the list shows the defaults, and after a restart they're still cleared. A community link opens the browser, and coming back to Redbound shows the menu, then the game.
- [ ] **Step 5: Commit:** `git commit -m "Port menu: Game page (data, records, language) and About page"`

---

### Task 6: Import screen in QML, and importing another `.deb` from the menu

**Files:**
- Create: `port/menu/ImportModel.{h,cpp}`, `qml/symbian/ImportWindow.qml`
- Modify: `port/platform/ImportPage.{h,cpp}` (delete the `ImportPage` class; keep `ImportWorker`; rename the files to `ImportWorker.{h,cpp}`), `port/menu/PortMenuHost.{h,cpp}`, `app/main.cpp`, `redbound.pro`, `qml.qrc`, `docs/qml-api.md`

**Interfaces:**
- Consumes: `ImportWorker` (`progress(int files, int percent)`, `done(bool ok, QString error, bool knownVersion)`, `cancel()`, `result()`), `findDebCandidates()`, `defaultGameDir()`, `I18nModel`.
- Produces:

```cpp
class ImportModel : public QObject {
	Q_OBJECT
	Q_PROPERTY(QStringList candidates READ candidates NOTIFY candidatesChanged)
	Q_PROPERTY(bool busy READ busy NOTIFY stateChanged)
	Q_PROPERTY(int files READ files NOTIFY stateChanged)
	Q_PROPERTY(int percent READ percent NOTIFY stateChanged)
	Q_PROPERTY(QString error READ error NOTIFY stateChanged)  // empty, or the last failure's text
	Q_PROPERTY(bool firstRun READ firstRun CONSTANT)          // no data yet: "Quit" instead of "Back"
public:
	Q_INVOKABLE void search();
	Q_INVOKABLE void start(const QString& debPath);
	Q_INVOKABLE void chooseFile();      // QFileDialog::getOpenFileName(0, t("import.choose"), "F:/", "*.deb"), then start()
	Q_INVOKABLE void keepUnknown(bool keep); // the answer to unknownVersion()
	Q_INVOKABLE void leave();           // Quit/Back: cancels a running import, waits for the thread, finished(false)
signals:
	void candidatesChanged();
	void stateChanged();
	void unknownVersion();              // asks the QML for a QueryDialog (import.unknown_version)
	void finished(bool imported);
};
// PortMenuHost
bool execImport(bool firstRun); // shows ImportWindow.qml in the same view; true if data was imported
```
  `ImportModel` does what `ImportPage` does today, with the same rules (the worker never touches the UI; for an unknown hash the data stays only if the user keeps it; the logs `Import: …` stay as they are). `ImportWindow.qml` uses the same key set (`import.*`), touch-sized rows (`ListItem`, at least 56 px), a `ProgressBar`, a `game.section_language` selector, and a toolbar with "Quit" (`import.quit`) on the first run or `toolbar-back` (*new* `import.back`) otherwise. `execImport` sets the view's source to `ImportWindow.qml` (and back to `PortMenu.qml` before the next `exec`), puts the `importer` context property in place, and blocks until `finished`.
- `main.cpp`: `runImportPage()` becomes `PortMenuHost::instance().execImport(true)`. In the level loop, `result.reimport` does: `widget->hide()`, `chdir(userDataDir().c_str())` (the import replaces the directory the game is chdir'ed into), `execImport(false)`, then `useImportedData(options)` whatever the answer (the old data if nothing was imported), `widget->showFullScreen()`, `platform.restoreContext()` if `platform.contextLost()`, and `continue` with the attract menu.

- [ ] **Step 1: Implement** `ImportModel`, `ImportWindow.qml`, `execImport`, the `main.cpp` changes, and delete `ImportPage`. Run `grep -rn "ImportPage" app port redbound.pro` and expect nothing.
- [ ] **Step 2: Run** `check_qml.bat` (`qml_check` also creates `ImportWindow.qml` with an `ImportModel` in place) and `build_tests.bat`. Expected: both OK.
- [ ] **Step 3: Build** with `build_symbian.bat`. Expected: Build OK.
- [ ] **Step 4: Device check** (Review Focus 5): (a) first run without `F:/Redbound/data`: the QML import screen lists `F:/Download/Bounce_Evolution.deb`, imports with progress, and the attract menu starts; (b) from the menu, "Import another .deb" with a truncated copy: an error shows, Back returns to the attract menu, and level 1 still plays with the old data; (c) the same with the good `.deb`: it imports, and the attract menu starts with the new data; (d) "Choose file…" opens the native dialog and the import works from it; (e) the End key during an import from the menu: the app exits, and no `.partial` directory is left (`importDeb` removes it on cancel).
- [ ] **Step 5: Commit:** `git commit -m "Import screen in QML, shared with the port menu; import another .deb from the menu"`

---

### Task 7: Documentation, cleanup and a full device run

**Files:**
- Modify: `docs/port-menu.md` (rewrite for the Symbian menu: how to open it, the sections, the config keys table from Global Constraints, languages; remove the ImGui, desktop keys, notifications, updates and icon sections), `README.md` (Phase 1 note replaced; requirements now include Qt Quick Components for Symbian 1.1, which the `.sis` asks for), `docs/architecture.md` (the menu host, the models, the blocking `exec`), `docs/building.md` (`check_qml.bat`, the Simulator Qt it needs, the `qml.qrc` rule), `CONTRIBUTING.md` (QML rules: `qml.qrc`, `docs/qml-api.md`, `i18n.t(...) + i18n.rev`), `docs/superpowers/plans/2026-11-27-symbian-port.md` (the Phase 2 outline points to this plan)
- Delete: `spikes/menuspike/`

- [ ] **Step 1: Update the docs** as listed, and delete the spike.
- [ ] **Step 2: Run** `build_tests.bat`, `check_qml.bat` and `build_symbian.bat` (and `build_symbian.bat unsigned`). Expected: all OK, both `.sis` files present.
- [ ] **Step 3: Full device run** (the user): a clean install over 1.2.0 Phase 1 (the config is kept); first-run import; every menu page from both the attract menu and level 1; a change of every setting; level 1 with all 14 apples; level 2, with a record that shows on the Game page; a restart that keeps the settings and the records; the End key with the menu open.
- [ ] **Step 4: Commit:** `git commit -m "Port menu docs; remove the menu spike"`

---

## Not in this plan

- Harmattan (`qml/harmattan/`, `com.nokia.meego 1.0`): Phase 3, against the same `docs/qml-api.md`.
- Screenshots, notifications, the FPS counter's "FPS" label in the menu font, and updates.
- French, Italian and Portuguese texts for the new keys (they fall back to English).

## Execution notes for the next session

- Read this file, the Phase 1 plan's Decisions and Global Constraints, `~/Documents/Symbisend/CLAUDE.md` (QML and build gotchas) and `docs/architecture.md`.
- Task 0 is done (see its Outcome). Next: Task 1. Order: 1 → 2 → 3, then 4, 5 and 6 in any order, then 7.
- Progress ledger: `.superpowers/sdd/2026-12-14-symbian-port-menu/progress.md` (git-ignored; its `Ruling:` lines are the decisions made so far).
- `build_symbian.bat` and `check_qml.bat` run from PowerShell/cmd, not Git Bash.
- The user does every device check on real hardware. Hand over the `.sis` path and what to look for in `redbound.log` (`Menu:`, `GL:`, `Import:` lines). Never claim a device result that wasn't reported back.
