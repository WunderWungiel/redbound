# Controls

Touch, the phone keypad and keyboards work at the same time; the touch scheme, including the experimental
accelerometer, is chosen in the [port menu](port-menu.md) (`controls.touch`). `app/PlayerInput.cpp`
merges all devices into one command per frame.

## Schemes

| Scheme | Movement | Camera |
| --- | --- | --- |
| Classic (tank) | forward/back moves, left/right turns Bounce | follows behind Bounce |
| Modern | relative to the camera (up moves away from the camera, left goes to the left of the screen) | rotated by the player (yaw and limited pitch) |

The scheme follows what is being used: the keys select classic, touch selects modern. When the scheme changes, the camera keeps its direction. On level 2
only the sideways component steers.

Vertical limits of the modern camera: it looks down on Bounce from up to about 69 degrees above; it never goes lower
than 0.12 rad of elevation (so it stays above the ground), and pushing further tilts the view upward instead, up
to about 33 degrees above the horizon, to look at the sky.

## Keys

W/S, the arrows or 8/2 on the phone keypad move forward and back; A/D, the arrows or 4/6 turn (classic scheme).
Space, 5, 0 or Select jump.

## Touch

The touch scheme is `controls.touch`: `modern` (the default), `classic` or `accelerometer`.

- **Modern**: a finger landing on the left half is a virtual stick for movement (it starts where the finger lands:
  radius 14 % of the screen height, 8 % dead zone, with a response curve so small movements are fine and large ones
  fast); a finger on the right half drags the view directly, like the camera of mobile open world games (a swipe
  across the whole screen width turns the camera a turn and a quarter, scaled by the camera sensitivity, smoothed
  over about 50 ms). While moving without touching the view for one second, the
  camera turns gradually behind the direction of movement (up to 1.2 rad/s), never swinging around when Bounce moves
  toward the camera.
- **Classic** (in the style of Bounce Touch): one finger anywhere swipes to move relative to the camera (a quick
  flick released within 220 ms keeps Bounce sliding for 0.35 s); holding it still for 200 ms rotates the camera
  toward that side of the screen, easing in and out (up to 1.8 rad/s, scaled by the camera sensitivity).
- In both, a **double tap** (two short taps within 350 ms) jumps, and the top left corner pauses.
- When the game loses the foreground (a call, a notification, the task switcher), every finger is released, because
  Symbian does not always send the end of a touch that was interrupted.

## Accelerometer

Chosen with `controls.touch=accelerometer`. The screen is always locked to landscape, so the tilt axes never flip
in the middle of a level. Tilting moves Bounce like on the N900 (full input at about 20 degrees,
adjustable, with dead zones of 0.14 sideways and 0.08 forward; each axis can be inverted) and a sharp shake (more than
12 m/s² away from the smoothed gravity, at most every 0.7 s) jumps; tilting, even quickly, does not. The tilt is measured as the real angle of the phone around each screen axis (from the
normalized gravity, with `atan2`), relative to the neutral position, so it responds the same forward and backward
however upright the phone is held; measuring the gravity component instead (the sine of the angle) flattens out near
vertical and made reversing almost impossible. The smoothing starts from the first real reading. The neutral position is taken when Bounce becomes controllable and when the game resumes.
Options: `controls.tilt_sensitivity`, `controls.tilt_invert_x`, `controls.tilt_invert_y` and `controls.tilt_camera`
(`follow` or `fixed`).

As in the original, the camera is not controlled by the player in this scheme: where the level defines a camera guide
(`setguidingobject`, see `gameplay.md`), the camera follows it; elsewhere it follows the path (default) or stays
fixed. Tilting is always relative to where the camera looks.

## Pause and menus

| | Keys | Touch |
| --- | --- | --- |
| Pause (original menu) | Menu key, P | Tap the top left corner (every scheme) |
| Navigate the original menus | arrows, Select | tap |
| Resume | Menu key, P, Back | tap outside the buttons |
| Close the results card | Select | tap |

The pause menu also has a button that sends the game to the background, like the task switcher, and a gear in the
bottom right corner that opens the [port menu](port-menu.md).

## Vibration

The `pressure,N` action, used where the original N900 vibrated, vibrates the phone for 45 ms per unit (between 30 and
250 ms). It can be turned off with `controls.vibration=0`.
