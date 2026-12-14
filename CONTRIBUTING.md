# Contributing to Redbound

Thanks for your interest in Redbound. Issues and pull requests are welcome; every change is reviewed before it is
merged.

## Reporting issues

Open an issue with:

- the phone and system (for example "Nokia 808 PureView, Symbian Belle, Qt 4.8.1"),
- the Redbound version or commit,
- what happened and what you expected,
- `redbound.log` and `redbound.previous.log` from the data folder (`F:/Redbound`, else `E:/Redbound`, else
  `C:/Data/Redbound`).

Never attach files from the original game.

## Branches

The project follows Git Flow:

- `master` holds released versions only.
- `develop` is the integration branch.
- Work happens in `feature/<name>` or `fix/<name>` branches created from `develop`, and pull requests target
  `develop`.
- Releases are merged from `develop` into `master` and tagged (`v0.1.0`).

## Pull requests

- Keep each pull request focused on one change.
- Build without warnings in `app/` and `port/`, and make sure `build_tests.bat` ends with `=== Tests OK ===`,
  `check_qml.bat` with `=== QML OK ===` and `build_symbian.bat` with `=== Build OK ===` (see `docs/building.md`).
- Test on at least one real device and describe what you checked.
- Code, identifiers, messages and documentation are written in English. The code has no comments: explain design
  decisions in `docs/` instead.
- Player facing text in the port menu goes in `assets/lang/*.lang`, never hardcoded.
- Do not include any data from the original game.

## Code rules for the Symbian build

- **C++03 only** (`-std=gnu++98`, GCCE 4.4 and MinGW g++ 4.4). No `auto`, range-for, lambdas, `nullptr`,
  `override`, `enum class`, in-class member initialisers, `std::function`, `std::unique_ptr`, `std::thread`,
  `<chrono>`, `<random>`, `unordered_map`, `std::to_string`, `vector::data()`, `string::back()`/`pop_back()`,
  `std::isfinite` or `std::strtof`. Use constructor init lists, small interface classes with one virtual method
  instead of callbacks, `std::auto_ptr` or raw pointers with clear ownership, and index or iterator loops.
- **Qt 4.7.4 API only**, even though phones may run 4.8: no `QJsonDocument`, `QGLFunctions` or `QOpenGL*`, and
  connections use `SIGNAL()`/`SLOT()`. QtMobility 1.2 classes are global in the SDK (no `QTM_USE_NAMESPACE`).
- No buffer larger than 4 KB on the stack (the stack is 80 KB).
- Include `Paths.h`, `Config.h` and `zlib.h` by relative path (`"../launcher/Paths.h"`): the Symbian SDK has headers
  with the same names, and the file system ignores case.
- Paths in code use `/`. Drive letters only appear in `port/launcher/Paths.cpp`, behind `Q_OS_SYMBIAN`.
- Log lines are English and start with a `Component:` prefix (`Audio:`, `GL:`, `Import:`...).
- In `.pro`/`.pri` files, each `SOURCES`/`HEADERS` entry goes on its own line, every line but the last ends with
  ` \`, and there is never a literal `\n`.

## QML rules

- Every `.qml` file (and image) is listed in `qml.qrc`.
- `docs/qml-api.md` is the contract between C++ and QML: change it together with either side.
- Text is written as `i18n.t("key") + i18n.rev` (or `i18n.tf("key", arg) + i18n.rev`), so it follows a language
  change. New keys go in `en.lang` and `es.lang` at least.
- Settings are read with `config.value/flag/num`; QML never states a default. Keys, defaults and ranges are in
  `port/menu/SettingKeys.cpp`.
- Every `Page` sets `orientationLock: PageOrientation.LockLandscape`.

## AI assisted contributions

Redbound itself was written with the help of Claude (Anthropic) and is reviewed, tested and maintained by its
author. AI assisted contributions are welcome under the same rule: say so in the pull request, and make sure you
have reviewed, understood and tested every line you submit. Pull requests that look unreviewed (unrelated changes,
code that does not build, invented APIs, secrets or credentials) will be closed.

## License

By contributing you agree that your contribution is licensed under the GNU General Public License v2, the license of
the project.
