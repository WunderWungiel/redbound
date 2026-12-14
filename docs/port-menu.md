# Port menu

The port menu holds everything that is not part of the original game, so the original menus stay untouched. It is
built with Qt Quick 1.1 and Qt Quick Components for Symbian 1.1 (`qml/symbian/`; the C++ side is described in
[`qml-api.md`](qml-api.md)).

## Opening and closing

1. Open the original pause screen: tap the top left corner (or press the menu key or `P`). In the attraction demo any
   tap opens the main menu.
2. Tap the **gear** in the bottom right corner.

The menu covers the game, which stays paused with the audio stopped. The back button on the toolbar returns from a
page to the section list, and from the section list it closes the menu, back to the pause screen. The menu is always
in landscape. There is no other way in: Esc, the Back button and the three finger tap of 1.2.0 are not used, because
Symbian^3 and later phones have no such keys.

Changes are saved to `config.ini` when the menu closes.

## Sections

| Section | Contents | Configuration keys |
| --- | --- | --- |
| Game | Game data status and folder, *Import another .deb*, level 2 records (view and clear), language | `general.language` |
| Controls | Touch scheme, the accelerometer options (shown only with that scheme) and recalibration, camera sensitivity and vertical inversion, vibration | `controls.*` |
| Graphics | Render scale, FPS limit, FPS counter, water reflection; texture format and resolution | `graphics.*` |
| Audio | General, music and sound effects, each with mute and volume | `audio.*` |
| Improvements | Show the whole level | `improvements.visible_sections` |
| About | Version, credits, community links (Discord, GitHub, YouTube, Ko-fi, opened in the phone's browser), original game, libraries, license | |

*Import another .deb* ends the level and opens the import screen (the same one as on first run). The current data is
replaced only when the new import succeeds; either way the game then starts again at the attraction demo.

Settings apply when the menu closes, or at once while the game reads them every frame. Texture format, texture
resolution and *Show the whole level* apply when the next level starts.

## Configuration file

`config.ini`, in the data folder (`F:/Redbound`, else `E:/Redbound`, else `C:/Data/Redbound`), holds one
`key=value` per line, with no spaces around `=`. Flags are `1` or `0`. A number outside its range counts as the
nearest limit, and any other invalid value as the default, both in the game and in the menu.

| Key | Default | Values | Applies |
| --- | --- | --- | --- |
| `general.language` | `auto` | `auto` (system language) or a language code | at once |
| `audio.mute`, `audio.music_mute`, `audio.sounds_mute` | `0` | `1` / `0` (everything, music, sound effects) | on close |
| `audio.volume`, `audio.music_volume`, `audio.sounds_volume` | `1` | `0` to `1`, step `0.05` | on close |
| `controls.touch` | `modern` | `modern`, `classic`, `accelerometer` | on close |
| `controls.camera_sensitivity` | `1` | `0.3` to `3`, step `0.1` | every frame |
| `controls.invert_y` | `0` | `1` / `0` | every frame |
| `controls.tilt_sensitivity` | `1` | `0.4` to `2.5`, step `0.1` | every frame |
| `controls.tilt_invert_x`, `controls.tilt_invert_y` | `0` | `1` / `0` | every frame |
| `controls.tilt_camera` | `follow` | `follow`, `fixed` | every frame |
| `controls.vibration` | `1` | `1` / `0` | at each vibration |
| `graphics.texture_format` | `16bit` | `16bit` (opaque textures as RGB565, the others as RGBA4444), `32bit` (RGBA8888, twice the graphics memory) | next level start |
| `graphics.texture_scale` | `1` | `1`, `2` (every texture at half resolution, a quarter of the memory). The game uses `2` by itself when `GL_MAX_TEXTURE_SIZE` is below 2048, and for the rest of the level after a `GL_OUT_OF_MEMORY` | next level start |
| `graphics.water_reflection` | `0` | `1` / `0`: draw the scene a second time for the reflection on water | on close |
| `graphics.render_scale` | `1` | `0.5` to `1`, step `0.05`: the scene is drawn at this fraction of the screen size and stretched; the HUD and menus stay sharp | every frame |
| `graphics.fps_limit` | `30` | `0` (unlimited), `30`, `60` | on close |
| `graphics.show_fps` | `0` | `1` / `0` | every frame |
| `improvements.visible_sections` | `1` | `1` / `0` | next level start |

The defaults, ranges and choices come from one table, `port/menu/SettingKeys.cpp`, which the game and the
menu both read through (`settingValue`, `settingNum`, `settingFlag`).

## Languages

Included languages: English, Spanish, Portuguese, French and Italian. The texts added for the Symbian menu are only
in English and Spanish so far; in the other languages they show in English. Texts live in `assets/lang/<code>.lang`
as `key = text` lines (UTF-8; `\n` for line breaks; lines starting with `#` are ignored). `assets/lang/languages`
lists the available codes. The system language is taken from `QLocale`; missing keys fall back to English. A language
change in the menu applies at once.

To add a language:

1. Copy `en.lang` to `<code>.lang` and translate the texts, keeping the keys and any `%s` or `{name}`
   placeholders.
2. Set `language.name` to the language's own name.
3. Add the code to `assets/lang/languages`, and both files to `redbound_lang.sources` in `redbound.pro`.

Languages can also be tested without rebuilding by placing the file in the `lang/` folder of the data folder,
together with a `languages` file.

## Not on Symbian

The 1.2.0 menu (Dear ImGui, on the `master` branch) also had update checks, controller options, desktop display
options (fullscreen, vertical sync, resolution), screenshots and on-screen notices. The Symbian version has none of
them, and ignores their keys.
