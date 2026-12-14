# MeeGo Harmattan (planned)

Not started. The N9 and N950 run Qt 4.7.4 with QtMobility 1.2, like the Symbian SDK, so the C++ side should build
with little change. What is known so far:

- **Build.** Madde target `harmattan_10.2011.34-1_rt1.2` (`C:\QtSDK\Madde`): `mad qmake && mad make &&
  mad dpkg-buildpackage`, through a `build_harmattan.bat`. Packaging in `qtc_packaging/debian_harmattan/`: control,
  rules, an Aegis manifest (no tokens expected; check that the accelerometer needs none), a `.desktop` file and an
  80x80 icon.
- **Platform code** behind `#ifdef MEEGO_EDITION_HARMATTAN`: data in `/home/user/MyDocs/Redbound`, `.deb` search in
  `MyDocs` and `MyDocs/Downloads`, full screen at 854x480 landscape, swipe-to-background as `FOCUS_LOST`, pause on
  `QEvent::WindowDeactivate`, and a display blanking pause through `QmSystem`'s `QmDisplayState`
  (`setBlankingPause`). `applauncherd` is not used (it is a GL app).
- **QML.** A separate `qml/harmattan/` tree using `com.nokia.meego 1.0`, against the same C++ objects
  ([`qml-api.md`](qml-api.md)). The port menu and the import screen are both QML already, so only the QML tree
  changes.
- **To check on the device:** GLES2 through `QGLWidget` (SGX530 has PVRTC, so `graphics.texture_format=32bit` may
  suit it as the default), PulseAudio latency with `QAudioOutput`, and `QMediaPlayer` MP3 playback through GStreamer.
