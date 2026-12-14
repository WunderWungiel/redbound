<div align="center">
  <img src=".github/assets/images/redbound/title.png" alt="Redbound" width="80%" />
</div>

<div align="center">
  <a href="https://github.com/alox-dev/redbound/releases">
    <img src="https://img.shields.io/github/v/release/alox-dev/redbound?color=2ea44f&label=Download&logo=github" alt="Releases" />
  </a>
  <a href="https://discord.gg/WXe65ENvwq">
    <img src="https://img.shields.io/badge/Discord-Join_Community-5865F2?logo=discord&logoColor=white" alt="Discord" />
  </a>
  <a href="https://www.youtube.com/@aloxdev">
    <img src="https://img.shields.io/badge/YouTube-Subscribe-FF0000?logo=youtube&logoColor=white" alt="YouTube" />
  </a>
  <a href="https://ko-fi.com/aloxdev">
    <img src="https://img.shields.io/badge/Ko--fi-Support_me-FF5E5B?logo=ko-fi&logoColor=white" alt="Ko-fi" />
  </a>
</div>

<br />

**Redbound** is a source port of **Bounce Evolution**, the 3D tech demo that Rovio Mobile made for the Nokia N900 in 2009. The goal is to free the demo from the N900: the original levels, physics, logic, sounds and menus running natively on modern devices, with modern controls, without emulation.

> [!IMPORTANT]
> **No game data is included.** Redbound contains nothing from the original game. To play, you need your own copy of the original Nokia N900 package (`.deb`); Redbound imports the levels, models, textures, sounds and music from it.

> [!NOTE]
> **Not affiliated with Nokia or Rovio.** Bounce Evolution was developed by Rovio Mobile and published by Nokia. Bounce is a trademark of Nokia. Redbound is an independent, non-commercial fan project.

<br />

<div align="center">
  <img src=".github/assets/images/redbound/screenshots/0.png" alt="Gameplay Screenshot 1" width="32%" />
  <img src=".github/assets/images/redbound/screenshots/1.png" alt="Gameplay Screenshot 2" width="32%" />
  <img src=".github/assets/images/redbound/screenshots/2.png" alt="Gameplay Screenshot 3" width="32%" />
</div>

---

## How this project was made

Redbound was written with the help of **Claude** (Anthropic). The original binary and data formats were studied, and the game logic, physics, renderer, audio, menus and platform layers were reimplemented with AI assistance. The project is directed, reviewed, tested on real hardware and maintained by **Alox**, who checks every change before it lands. The AI involvement is stated openly here and in the in-game About screen.

---

## Features

**The original game**
- Attraction demo, main menu, credits and pause menu, with the original sprites and fonts.
- Level 1: the countryside level with its 14 apples, cutscenes, log puzzle and results card.
- Level 2: the arcade rail level, with boost arrows, slow zones, time arcs, falls and the top three records.
- Music, ambient sounds and effects, as in the original.

**Added by the port**
- Import screen: Redbound finds your `.deb` on the phone, or lets you choose it, then extracts and verifies it (SHA-256).
- A port menu (Qt Quick), opened with the gear on the pause screen: every setting, the level 2 records, the language
  and importing another `.deb`.
- Touch controls (two schemes), the accelerometer, phone keypads and keyboards, and vibration where the N900 vibrated.
- 16-bit textures and an optional half resolution, so level 1 fits in the graphics memory of Symbian phones.
- Pause in the background: calls, the task switcher and the screen lock pause the game and the audio.
- Fixes: the butterfly is animated during play, Bounce's eyes are hidden behind foliage, transparency sorting.

The port menu needs **Qt Quick Components for Symbian 1.1**. The `.sis` declares it as a dependency: if the phone
refuses the installation for that reason, install the components from the Qt SDK first.

---

## Platforms

| Platform | Status |
| :--- | :--- |
| **Symbian** Anna and Belle (Qt 4.7.4 or newer, QtMobility 1.2) | Supported |
| **Symbian^3** with the Qt 4.7.4 and QtMobility 1.2 runtime installed | Should work, untested |
| **MeeGo Harmattan** (Nokia N9, N950) | Planned ([notes](docs/harmattan.md)) |

The Linux, Windows and Android versions (1.2.0, SDL2) are on the `master` branch; this branch is the Symbian port.

---

## Input support

| Input | How it works |
| :--- | :--- |
| **Touch** | Modern (default): the left half is a virtual stick, the right half turns the camera. Classic: one finger swipes to move and holding still turns the camera toward that side. A double tap jumps in both |
| **Accelerometer** *(experimental)* | Chosen in the port menu: tilt to move (like the N900), shake to jump |
| **Phone keypad** | 8/2/4/6 move, 5 or 0 jump |
| **Keyboard** (E7, Bluetooth) | W/S or arrows move, A/D or arrows turn, Space jumps |
| **Vibration** | Where the original N900 vibrated; can be turned off |

---

## Getting started

1. Get your own copy of the original package, `Bounce_Evolution.deb` (for example, from your N900 or your own backup
   of it). The supported version has this SHA-256:
   ```text
   09e0b3abc8c422ffaa3a2fca7e796749d6ad6797137b840d84e28938c6401ab4
   ```
   *Other versions are imported too, after a warning that they may not work correctly.*
2. Install `redbound-1.2.0-symbian.sis` from the [releases page](https://github.com/alox-dev/redbound/releases) (or
   build it as described below). It is self-signed: if the phone refuses it, allow the installation of all
   applications in the Application manager settings.
3. Copy the `.deb` to the phone over USB: to the root of the mass memory or memory card, or to its `Download`,
   `Downloads`, `Redbound` or `Others` folder.
4. Start Redbound. The import screen finds the `.deb` (or press *Choose file…*) and imports it, which takes a few
   minutes.
5. Play. The demo starts; tap to open the main menu and pick a level.

### Where Redbound keeps its files

Everything lives in one folder: `F:/Redbound` (the mass memory on phones such as the 808), else `E:/Redbound`, else
`C:/Data/Redbound`. A folder that already holds imported data is always preferred. It contains:

| File | Contents |
| :--- | :--- |
| `data/` | The imported game data |
| `config.ini` | Settings, written by the port menu ([keys](docs/port-menu.md#configuration-file)) |
| `level2.scores` | Level 2 records |
| `redbound.log`, `redbound.previous.log` | The log of this run and of the previous one; attach it to bug reports |

---

## How to play

- **Attraction demo**: the original self-running demo of level 1.
- **Level 1**: roll through the countryside and collect all 14 apples.
- **Level 2**: race along the rails for as long as the timer lasts. Arrows boost you, arcs add time, barriers slow
  you down. Your distance is compared with the records.

### Controls

| Action | Touch | Keys |
| :--- | :--- | :--- |
| **Move** | Left half (modern) or swipe anywhere (classic) | 8/2/4/6, arrows, W/A/S/D |
| **Jump** | Double tap | 5, 0, Space, Select |
| **Pause** (original menu) | Tap the top left corner | Menu key, P |
| **Close the pause menu** | Tap outside the buttons | Menu key, P, Back |

The pause menu also has a button that sends Redbound to the background, and a gear that opens the port menu. See [`docs/controls.md`](docs/controls.md)
for details.

---

## Building

Full instructions are in [`docs/building.md`](docs/building.md). In short, on Windows with the Qt SDK (Symbian^3
Qt 4.7.4 target and the Qt 4.8.1 desktop MinGW kit):

```bat
:: once, from Git Bash: bash scripts/setup-ka3d.sh
build_tests.bat
build_symbian.bat
```

`build_symbian.bat` produces `redbound-1.2.0-symbian.sis` (self-signed); `build_symbian.bat release unsigned`
produces `redbound-1.2.0-symbian-unsigned.sis`.

---

## Tested on

| Device | Platform |
| :--- | :--- |
| Nokia 808 PureView | Symbian Belle (Qt 4.8.1) |

---

## Repository structure

| Path | Contents |
| :--- | :--- |
| `app/` | The game: level session, input, level menu, HUD, sky, launch options, frame limiter |
| `game/` | Platform independent core: trigger interpreter and actions, ball physics, rails, with unit tests |
| `port/` | Platform layer: Qt platform facade, port menu and import screen (C++ side), scene world and ball controller, OpenGL ES 2 renderer, audio, 2D UI, config and languages, `.deb` importer |
| `qml/symbian/` | The port menu and import screen (Qt Quick) |
| `platforms/symbian/` | The `.sis` icon (SVG Tiny 1.2) |
| `assets/` | Files shipped with the game: languages (`lang/`), the menu gear (`ui/`), icon sources |
| `tests/` | Desktop test harness (qmake, Qt 4.8.1 MinGW) and its support code |
| `scripts/` | `setup-ka3d.sh` (clones and patches KA3D) |
| `tools/` | Development tools: `hgr-dump` (scene inspector), `pvr2png` (texture converter), binary analysis scripts |
| `third_party/` | Bundled dependencies (dr_libs, stb, PVRTC decompressor, zlib) and the KA3D patches |
| `docs/` | Technical documentation |

---

## Documentation

| Document | Contents |
| :--- | :--- |
| [`docs/building.md`](docs/building.md) | Building, testing and packaging the Symbian version |
| [`docs/architecture.md`](docs/architecture.md) | Modules, program flow, level sessions, audio, 2D interface |
| [`docs/controls.md`](docs/controls.md) | Input devices, control schemes, touch and accelerometer in detail |
| [`docs/port-menu.md`](docs/port-menu.md) | The port menu, configuration keys, adding languages |
| [`docs/qml-api.md`](docs/qml-api.md) | The contract between the C++ side and the QML |
| [`docs/gameplay.md`](docs/gameplay.md) | Ball physics, camera, level 1 and the level 2 rail mode |
| [`docs/level-format.md`](docs/level-format.md) | The `.hgr` levels, user properties, triggers and their 88 actions |
| [`docs/rendering.md`](docs/rendering.md) | OpenGL ES 2 renderer, effects, lightmaps, water, sky, KA3D patch |
| [`docs/harmattan.md`](docs/harmattan.md) | Notes for the planned MeeGo Harmattan version |

---

## Community

- **Discord**: https://discord.gg/WXe65ENvwq
- **YouTube**: https://www.youtube.com/@aloxdev
- **GitHub**: https://github.com/alox-dev/redbound

## Contributing

Issues and pull requests are welcome; read [`CONTRIBUTING.md`](CONTRIBUTING.md) first. Pull requests target the `develop` branch and are reviewed before merging. AI assisted contributions are accepted when stated and fully reviewed by their author.

## Support

If you enjoy Redbound and want to support its development, you can do so on [Ko-fi](https://ko-fi.com/aloxdev). Thank you!

---

## Credits

- **Alox**: project direction, review, testing and maintenance.
- **Claude** (Anthropic): AI assistant used to write the code and documentation.
- **Rovio Mobile** and **Nokia**: the original Bounce Evolution (2009).
- **Jani Kajala**: the KA3D engine.
- **Libraries**: Qt and QtMobility, dr_libs, stb, the PVRTC decompressor by Imagination Technologies and zlib.

## License

Redbound is licensed under the [GNU General Public License v2](LICENSE), the license of the KA3D engine it is built on. Bundled libraries keep their own licenses: dr_libs (public domain / MIT-0), stb (public domain / MIT), PVRTC decompressor (MIT) and zlib (zlib). Qt and QtMobility (LGPL v2.1) come with the phone or the Qt runtime installers.

Bounce Evolution and its data remain property of their owners.