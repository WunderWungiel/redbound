# Redbound QML API

The port menu is Qt Quick 1.1 with Qt Quick Components for Symbian 1.1
(`import QtQuick 1.1`, `import com.nokia.symbian 1.1`), in `qml/symbian/` and
compiled into the binary through `qml.qrc`. `PortMenuHost` owns one
`QDeclarativeView` and exposes three C++ objects to it as context properties:
`config`, `i18n` and `portMenu`. While the import screen is up it also exposes
`importer` (`ImportModel`). Harmattan ([`harmattan.md`](harmattan.md)) will add another QML tree against
the same contract.

Rules for QML in `qml/`:

- Every file goes into `qml.qrc`; `check_qml.bat` loads all of them and fails on
  a missing file, a component error or any QML warning.
- Every `Page` sets `orientationLock: PageOrientation.LockLandscape`. A Page's
  default (`Automatic`) resets `screen.allowedOrientations` to the sensor and
  rotates the whole app, the game included.
- Never write a default for a setting in QML: read it from `config`. Text is
  translated with `i18n.t("key") + i18n.rev` (or `i18n.tf("key", arg) + i18n.rev`);
  `i18n.rev` is always the empty string, so the `+` adds no text, and reading it
  is what makes the binding follow a language change. Every key used in `qml/`
  must exist in `assets/lang/en.lang`.
- `ConfigModel` methods are `Q_INVOKABLE`, not properties: a binding that calls
  `config.value/flag/num/...` should also read `config.rev` to be re-evaluated
  when a setting changes. The shared rows below already do this.

## `config` - `ConfigModel`

Settings and metadata from one table (`port/menu/SettingKeys.cpp`). Unknown keys
log `Menu: unknown setting <key>` once, read as `""`/`false`/`0`, and are never
written.

- `rev` (int, read-only, NOTIFY `changed`) - goes up by 1 each time a setting
  changes; `changed()` is emitted at the same time.
- `value(key)` - the stored choice/flag/number if valid, otherwise the default.
  Numbers are formatted with `%g`. `""` for an unknown key.
- `flag(key)` - bool for a flag key; `false` for an unknown or non-flag key.
- `num(key)` - double for a number key (clamped to its range), or the numeric
  value of a choice/flag key; `0` for an unknown key.
- `minimum(key)`, `maximum(key)`, `step(key)` - number range metadata; `0` for
  keys that are not numbers.
- `choices(key)` - list of the allowed strings for a choice key (`["modern",
  "classic", "accelerometer"]`); empty for other keys.
- `setValue(key, value)` - writes a choice key; a value not in `choices(key)` is
  ignored. Does nothing for non-choice keys.
- `setFlag(key, on)` - writes `"1"`/`"0"` for a flag key.
- `setNum(key, value)` - clamps to `minimum`..`maximum`, rounds to `step`, and
  stores it with `Config::setNum` (`%g`). Used on slider release, not during a
  drag.

The models snapshot the values when the view is created; `PortMenuHost::exec`
calls `clearChanges()` before each opening. C++ reads
`ConfigModel::changedKeys()` (sorted keys whose value differs from the snapshot)
after the menu closes, plus the result flags, through `PortMenuResult`.

## `i18n` - `I18nModel`

Texts come from the existing `.lang` files (`assets/lang/`), so a key missing in
another language falls back to English, and a key missing everywhere reads as
the key name itself.

- `rev` (string, read-only, NOTIFY `revChanged`) - always `""`; appended to
  text bindings (`i18n.t("key") + i18n.rev`) to make them re-evaluate when
  `setLanguage()` changes the language, without adding any visible text.
- `language` (string, read-only, NOTIFY `revChanged`) - `"auto"` or the stored
  code, as in `general.language`.
- `t(key)` - the UTF-8 text; `\n` in the `.lang` file is already a line break.
- `tf(key, arg)` - `t(key)` with the first `%s` or `%d` replaced by `arg`.
- `languages()` - list of `{ code, name }`, in file order: the first entry is
  `"auto"` with `name` = `t("game.language_auto")`, then each code from
  `assets/lang/languages` with its `language.name`.
- `setLanguage(code)` - `"auto"` or a known language code: stores
  `general.language`, reloads the strings and emits `revChanged`. An unknown
  code is ignored.

Writing `general.language` does not bump `config.rev`: it is not in the setting
table (`I18nModel` owns it). `PortMenuHost` reports `"general.language"` in
`PortMenuResult::changedKeys` when it differs from before the opening.

## `portMenu` - `PortMenuApi`

Actions and read-only facts about the app for the menu pages. No GL and no
view; the host blocks the game loop while the QML is up.

Properties:

- `version` (string, constant) - `VERSION` from `redbound.pro` (`1.2.0`), or
  `dev` in a build without it.
- `dataDir` (string, constant) - `defaultGameDir()`, the folder holding
  `config.ini`, the log, records and the imported `data/`.
- `dataOk` (bool, constant) - `gameDataPresent(dataDir)`.
- `recordsRev` (int, read-only, NOTIFY `recordsChanged`) - goes up when
  `clearRecords()` runs.

Methods:

- `close()` - closes the menu and returns to the paused game.
- `quitGame()` - closes the menu and asks the session to quit.
- `reimport()` - closes the menu and asks the session to end and show the
  import screen.
- `recalibrate()` - marks `PortMenuResult::recalibrate` for the accelerometer;
  the menu stays open (the page shows an `InfoBanner`).
- `records()` - level 2 records in metres, best first, as a list of ints
  (`[3500, 2000, 1000]` until changed).
- `recordsAreDefault()` - true while the records are the three defaults.
- `clearRecords()` - deletes the records file, logs `Menu: records cleared`,
  bumps `recordsRev` and emits `recordsChanged()`.
- `openUrl(url)` - opens an external URL with `QDesktopServices::openUrl` and
  logs `Menu: open url <url>`.

Signals:

- `closeRequested()` - emitted by `close()`, `quitGame()` and `reimport()`. The
  host's nested `QEventLoop` leaves on it and returns a `PortMenuResult`; the
  host also leaves if `GameWidget::quitQueued()` is set (End key, exit command,
  task switcher close while the menu is open), with `result.quit = true`.
- `recordsChanged()` - backs `recordsRev`.

## `importer` - `ImportModel`

Shown in `ImportWindow.qml` during the first-run import and after "Import
another .deb" from the Game page. It runs the import on an `ImportWorker`
thread and never touches widgets.

Properties:

- `candidates` (list of strings, read-only, NOTIFY `candidatesChanged`) - the
  `.deb` files found by `findDebCandidates()`, in search order.
- `busy` (bool, read-only, NOTIFY `stateChanged`) - true while the worker runs.
- `files` (int, read-only, NOTIFY `stateChanged`) - files imported so far.
- `percent` (int, read-only, NOTIFY `stateChanged`) - progress from 0 to 100.
- `error` (string, read-only, NOTIFY `stateChanged`) - empty, or the last
  failure's translated text (`import.failed` with `{error}` filled in).
- `sha` (string, read-only, NOTIFY `stateChanged`) - SHA-256 of the package
  while the unknown-version question is waiting for `keepUnknown()`, otherwise
  empty.
- `firstRun` (bool, constant) - true when there was no data yet: the toolbar
  shows "Quit" (`import.quit`) instead of the back button (`import.back`).

Methods:

- `search()` - re-runs `findDebCandidates()`, logs `Import: ...` lines and
  emits `candidatesChanged()`. The constructor calls it once.
- `start(debPath)` - starts importing that `.deb` into `defaultGameDir()`;
  ignored while busy or waiting for the unknown-version answer.
- `chooseFile()` - opens the native file dialog titled `import.choose`
  starting at `F:/`, then calls `start()`.
- `keepUnknown(keep)` - answers `unknownVersion()`. Until then the new files
  wait in `<data folder>.partial` and the data in place is untouched. With
  `false` they are thrown away and the screen stays open (status cleared);
  with `true` they replace the data and the import finishes.
- `leave()` - Quit/Back: cancels and waits for a running worker, throws away
  an unanswered unknown version, then emits `finished(false)`.

Signals:

- `candidatesChanged()` - backs `candidates`.
- `stateChanged()` - backs `busy`, `files`, `percent`, `error` and `sha`.
- `unknownVersion()` - the package hash is not known; the QML opens a
  `QueryDialog` with `import.unknown_version` (`{sha}` replaced by `sha`) and
  calls `keepUnknown()` with the answer.
- `finished(bool imported)` - the import succeeded (`true`) or the user left
  (`false`); backs `imported()`.

## `PortMenuHost`

`PortMenuHost::instance().exec(GameWidget* game)` creates the view on first
use (`qrc:/qml/symbian/PortMenu.qml`, `SizeRootObjectToView`,
`WA_LockLandscapeOrientation` on Symbian, the three context properties above),
keeps it for the session, and:

1. calls `clearChanges()` and `reset()` on `PortMenuApi`, and `reset()` on the
   QML root (back to the section list);
2. hides the game widget, shows the view full screen
   (`SeparateWindowGameHidden`, the graphics system stays the Symbian default
   `openvg`), and logs `Menu: open`;
3. runs a `QEventLoop` until `closeRequested()`; a 100 ms timer polls
   `game->quitQueued()`;
4. collects `ConfigModel::changedKeys()` (sorted, plus `"general.language"` if
   it changed) and the result flags into `PortMenuResult`;
5. hides the view, shows and activates the game widget, calls
   `game->dropQueuedEvents()` (drops focus events queued while the menu was up,
   keeps `QUIT`, resets the mouse state), saves the config with `Config::save()`,
   and logs `Menu: closed after <ms> ms, changed <keys>`.

The QML root exposes `reset()` (pop to the section list), `openSection(index)`
and `back()` (pop a page, or `portMenu.close()` on the section list) for the
host and `qml_check`.

`PortMenuHost::instance().execImport(bool firstRun)` shows
`qrc:/qml/symbian/ImportWindow.qml` in the same view and keeps its
`WA_LockLandscapeOrientation` and graphics system. It creates an
`ImportModel(firstRun)` and puts it in the context as `importer`, shows the
view full screen and blocks in a `QEventLoop` until `importer.finished()`.
A 100 ms timer watches `GameWidget::quitQueued()` (End key, exit command)
and calls `importer.leave()`; on the first run, where there is no game widget
yet, a close event on the view does the same. It hides the view, clears the
`importer` context property and sets the source back to `PortMenu.qml` before
returning `true` when data was imported. It does not show or hide the game
widget (main does that around it).

## QML files in `qml/symbian/`

- `ImportWindow.qml` - `PageStackWindow` for the import screen: title and
  explanation, the found `.deb` rows (`ListItem`, at least 56 px, the selected
  one marked), the "no .deb" note, a `ProgressBar` and progress text while
  busy, the failure text, Import / Choose file / Search again buttons, the
  `game.section_language` selector, and the unknown-version `QueryDialog`.
  Its toolbar button is "Quit" on the first run and the stock `toolbar-back`
  with `import.back` otherwise; both call `importer.leave()`.
- `PortMenu.qml` - `PageStackWindow` (`showStatusBar: false`, `showToolBar:
  true`) whose first page is a `ListView` of the six sections in `tab.*`
  order: Game, Controls, Graphics, Audio, Improvements, About. The bottom
  toolbar has the stock `toolbar-back` button: it pops a page, or closes the
  menu ("Continue") on the section list. The section pages are
  `GamePage.qml`, `ControlsPage.qml`, `GraphicsPage.qml`, `AudioPage.qml`,
  `ImprovementsPage.qml` and `AboutPage.qml`. Each page is pushed with
  `pageStack.push(Qt.resolvedUrl(...))` and has its own `ToolBarLayout` back
  button that pops the page.

Shared setting rows (one file each, touch-sized: at least 56 px high, label on
the left, control on the right). They take `label` as already-translated text,
so a caller writes `label: i18n.t("key") + i18n.rev`:

- `SettingSwitch { key; label }` - a row with a `Switch` bound to
  `config.flag(key)` (through `config.rev`); tapping the row or the switch
  writes `config.setFlag(key, ...)`.
- `SettingSlider { key; label; valueText }` - a row with a horizontal `Slider`
  whose `minimumValue`, `maximumValue`, `stepSize` and `value` come from
  `config` for `key`. The slider only writes on `pressedChanged` to `false`
  (`config.setNum(key, value)`), so a drag writes one value, not one per step;
  `config.changed` pushes the stored value back into the slider. `valueText` is
  the formatted value shown beside it (e.g. `×1.0` or `50%`), bound by the page.
- `SettingChoice { key; label; choiceLabels }` - a `SelectionListItem` whose
  `subTitle` is the translated label of `config.value(key)`; tapping it opens a
  `SelectionDialog` listing `choiceLabels` (same order as `config.choices(key)`).
  Accepting writes `config.setValue(key, config.choices(key)[selectedIndex])`.
- `SettingHeading { text }` - a section title with a thin rule below.
- `SettingNote { text }` - a wrapped note between rows.
