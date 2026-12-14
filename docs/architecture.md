# Architecture

## Layers

```
app/        the game: one LevelSession per level, input, menus, HUD, frame limiter
  |
port/       platform layer on top of KA3D
  platform/   Qt facade: GameApplication, GameWidget (QGLWidget), Platform, Foreground, ImportWorker
  menu/       port menu and import screen: PortMenuHost and the objects the QML sees
  game/       SceneWorld (actions that touch the scene), BallController (player, camera, rails, shadows)
  render/     GLES2 backend (KA3D gr::Context implementation), effect parser, PVR loader, water reflection
  audio/      mixer (dr_wav / dr_mp3) played through QAudioOutput, music through QMediaPlayer
  ui/         2D sprites and bitmap fonts from the original .dat sheets
  overlay/    config.ini and languages
  launcher/   .deb importer, SHA-256, data and search paths
  |
game/       platform independent: Trigger interpreter, Actions, ball Physics, RailTrack (unit tested)
  |
KA3D        third_party/ka3d with third_party/ka3d-patches applied: scene graph, .hgr loader, math, particles

qml/symbian/         the port menu and import screen (Qt Quick 1.1)
platforms/symbian/   the .sis icon
```

Everything is C++03 (`-std=gnu++98`, the GCCE 4.4 default) and Qt 4.7.4 API with QtMobility 1.2. The build is one
qmake project, `redbound.pro`, put together from `.pri` files (see `building.md`). C++ code lives in the
`redbound` namespace.

## Program flow

`app/main.cpp` creates the `GameApplication` (a `QApplication` that also filters Symbian window server events),
opens the log, loads `config.ini` and the language. Without imported data it shows the import screen
(`PortMenuHost::execImport`), whose import runs in a `QThread` (`ImportWorker`) and reports progress through
`DebImportProgress`. Then it creates
the `GameWidget`, shows it full screen in landscape, waits for the landscape surface and runs one `LevelSession`
per level. A session ends by quitting, by requesting another level (`--play level02.hgr`, `--menu level01.hgr`), by
asking for a reload after the GL context was lost, or by asking to import another `.deb`; the next session runs in
the same process with the same widget.

`LevelSession::run`:

1. `loadScene`: GLES2 context, resource manager, loading screen, the `.hgr` scene, library objects
   (`load=` markers), fog, hidden helper meshes, cameras, background color, audio and ambient sounds.
2. `setupWorld`: `SceneWorld` with every trigger of the level, collectables, particles, sounds, vibration.
3. `setupPlayer` (levels, not the attraction demo): the ball model `bounce.hgr`, shadows, sphere triggers, ball
   parameters (`D_forminfo`), eye pose, rails and sky (level 2), boost particles, `T_restartLevel`.
4. Main loop: events, update (particles, ambient sounds, results, triggers, player or free camera, boost particles),
   render (water reflection, sky, scene, fade, blurred capture behind menus, HUD, logo, level menu), the frame
   limiter, then `swapBuffers`.

## The main loop and Qt

The game keeps its own loop instead of `QApplication::exec()`. Each frame starts with `Platform::pollEvents`, which
calls `QCoreApplication::processEvents()` and returns the `InputEvent`s that `GameWidget` collected from Qt's key,
touch, mouse, resize and focus events (`port/platform/Input.h`). The widget does not swap on its own
(`setAutoBufferSwap(false)`); the session calls `Platform::swapBuffers` once per frame. `Platform` also gives the
time, key state, the accelerometer (`QAccelerometer`), vibration (`QFeedbackHapticsEffect`) and the window state.

`app/FrameLimiter` paces frames against a fixed schedule (`graphics.fps_limit`, 30 by default) instead of sleeping a
fixed time, because `usleep` on Symbian oversleeps.

## Background and foreground

`port/platform/Foreground` decides whether the game is in front. It combines Qt activation, the Avkon
foreground-lost and foreground-gained events, window visibility and the task switcher button; the game is active
only when none of them says it is away. On `FOCUS_LOST` the session opens the original pause menu, pauses the audio,
stops drawing and resets every touch; `pollEvents` then waits on Qt events (100 ms at a time) instead of running
frames. On return the audio resumes, while the game stays paused until the player continues. Frame time is capped
at 0.1 s, so a long suspension does not reach the physics or the level 2 timer as one huge step.

If the GL context was lost while hidden (a failed swap, or an invalid context on return), the session ends with a
reload: `main` restores the context and loads the same level again from the start. The End key and the Exit
commands reach `GameApplication::symbianEventFilter` and end the game through a `QUIT` event. While a level runs, a
timer resets the inactivity timer so the screen saver does not start.

## Port menu

A tap on the gear (`app/PortMenuButton`, drawn while the original level menu is open) makes the session call
`PortMenuHost::exec`. The host owns one `QDeclarativeView`, created on first use and kept for the session. It hides
the game widget, shows the view full screen as its own window and runs a nested `QEventLoop`, so the game loop is
blocked: nothing is drawn or swapped and the audio stays paused until the menu closes. A 100 ms timer watches
`GameWidget::quitQueued()`, so the End key or a close from the task switcher still quits. Opening or closing the view
sends no Avkon foreground event, only window visibility changes, so the host drops the focus events the game widget
queued meanwhile.

The QML sees only C++ objects that never touch GL: `config` (`ConfigModel`, over `Config` and the table in
`SettingKeys`), `i18n` (`I18nModel`) and `portMenu` (`PortMenuApi`), plus `importer` (`ImportModel`) on the import
screen. See `qml-api.md`.

When the menu closes, the host saves `config.ini` and returns a `PortMenuResult` with the changed keys and the
requested actions, and `LevelSession::applyPortMenuResult` applies them (audio gains, touch scheme, frame limit,
water reflection, level sections, recalibration, quit, re-import). If the GL context was lost under the menu, the
level reloads as after a background loss. For a re-import the session ends, `main` hides the game widget, shows the
import screen and then starts again at the attraction demo.

Every QML `Page` locks landscape: a page's default orientation lock lets the sensor rotate the whole app, the game
included.

## Input

`PlayerInput` merges the keyboard and phone keypad, touch gestures and the accelerometer into a `PlayerCommand`.
Two schemes: classic (tank: turn and move forward, camera behind Bounce) and modern (movement relative to the camera,
which the player rotates). `controls.touch` picks the touch scheme: `modern`, `classic` or `accelerometer`. On
level 2 only the sideways component is used. See `controls.md`.

Pause (the original level menu) opens with the menu key, P, or the top left corner; in the attraction demo any tap
opens it. Tapping outside the buttons resumes. The gear on that screen opens the port menu.

## Audio

`port/audio/Audio.cpp` decodes WAV (dr_wav) and MP3 effects (dr_mp3) and mixes the voices in `Audio::mix`, with a
master gain plus separate music and effect gains (each with its own mute), a soft clip, and a pause for the
background. `MixerDevice` is a `QIODevice` that pulls from `mix`; it is played by a `QAudioOutput` that lives in its
own thread (`AudioThread`), so effects keep playing smoothly when the game runs at a low frame rate. Music is not
mixed: `QMediaPlayer` plays the MP3 from an absolute path (the media server opens it in its own process) and loops
it.

Level music comes from `music=` properties; `S_*` nodes are ambient emitters with `inradius`/`outradius`/`volume`,
attenuated by distance to the ball. Sounds from actions (`playsound`, `stopsound`) and from the ball (jump, impacts)
go through the same mixer.

## Graphics memory

Symbian phones have about 32 MB of graphics memory. The GLES2 backend converts decoded textures to 16 bits (RGB565,
or RGBA4444 when the texture has real alpha) unless `graphics.texture_format=32bit`, can halve them
(`graphics.texture_scale=2`), retries at half size on `GL_OUT_OF_MEMORY`, and logs the size of every texture and
the total per level. Water reflections are off by default (`graphics.water_reflection`).

## 2D interface

`port/ui/Ui.cpp` reads the original sprite sheets (`resources/images/*.dat` + `.png`) and bitmap fonts
(`resources/localization/FONT*.dat`), laid out on the original 800x480 coordinates and scaled to the screen. The
level menu (`app/LevelMenu`), HUD and results (`app/Hud`) use the original sprite names (`MENU_LEVEL_1`,
`LEVEL_2_HUD_TIME`...). Level 2 records are stored in `level2.scores` next to the game data.

## Log

Everything the game prints is also written to `redbound.log` in the data folder (`app/Log.cpp`), in English, each
line with a `Component:` prefix (`GL:`, `Audio:`, `Import:`, `Perf:`, `Window:`, `Symbian:`...); the previous run is
kept as `redbound.previous.log`. It is the main debugging tool on the phone.

## Launch options

`LaunchOptions` still parses the 1.2.0 command line, which a Symbian app normally does not get; level changes use
the same syntax internally:

```
redbound [--menu | --play] [level.hgr] [--import-deb file.deb] [--size WxH] [--dev]
         [--screenshot file.png] [--frames N] [--data DIR] [--camera NAME] [--var NAME=VALUE]
```

## Environment variables

| Variable | Effect |
| --- | --- |
| `REDBOUND_TRACE=1` | Traces of triggers, collisions, rails and scene changes |
| `REDBOUND_NO_AUDIO=1` | Starts without audio |
| `REDBOUND_ORIGINAL_SECTIONS=1` | Set from `improvements.visible_sections=0` |

Configuration keys are described in `port-menu.md`.
