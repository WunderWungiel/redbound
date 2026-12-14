// PlayerInput against tests/support/FakePlatform: touch taps and fingers,
// keypad keys and tilt, on an 800x480 surface.
#include "../../app/PlayerInput.h"
#include "../../port/overlay/Config.h"
#include "../support/FakePlatform.h"
#include <cstdio>

using namespace redbound;

static int failures = 0;
static const int W = 800, H = 480;
static const float DT = 1.f / 30.f;

static void check(bool ok, const char* what) {
	printf("%s %s\n", ok ? "ok  " : "FAIL", what);
	if (!ok) ++failures;
}

static InputEvent touch(InputEvent::Type type, int finger, float x, float y) {
	InputEvent e;
	e.type = type;
	e.finger = finger;
	e.x = x;
	e.y = y;
	return e;
}

static void reset(const char* scheme) {
	Config::get().set("controls.touch", scheme);
	fake::releaseAllKeys();
	fake::clearTilt();
	fake::setTicks(100000);
}

static void tap(PlayerInput& in, float x, float y) {
	in.handleTouch(touch(InputEvent::TOUCH_BEGIN, 0, x, y), W, H);
	fake::advanceTicks(50);
	in.handleTouch(touch(InputEvent::TOUCH_END, 0, x, y), W, H);
}

static void double_tap_jumps() {
	printf("-- double_tap_jumps\n");
	reset("modern");
	PlayerInput in;
	check(!in.update(DT, W, H, true).jump, "no jump before any tap");
	tap(in, 400, 240);
	fake::advanceTicks(100);  // second tap begins 150 ms after the first
	tap(in, 400, 240);
	bool jumped = false;
	for (int i = 0; i < 3; ++i) {
		if (in.update(DT, W, H, true).jump) jumped = true;
		fake::advanceTicks(33);
	}
	check(jumped, "a double tap jumps within 3 updates");
}

static void focus_lost_releases_fingers() {
	printf("-- focus_lost_releases_fingers\n");
	reset("modern");
	PlayerInput in;
	in.handleTouch(touch(InputEvent::TOUCH_BEGIN, 0, 100, 300), W, H);
	fake::advanceTicks(300);
	in.handleTouch(touch(InputEvent::TOUCH_MOVE, 0, 200, 300), W, H);
	PlayerCommand held = in.update(DT, W, H, true);
	check(held.moveX > 0.f, "the held finger moves the ball right before the focus loss");
	InputEvent lost;
	lost.type = InputEvent::FOCUS_LOST;
	in.handleTouch(lost, W, H);
	fake::advanceTicks(33);
	PlayerCommand after = in.update(DT, W, H, true);
	check(after.moveX == 0.f && after.moveY == 0.f, "FOCUS_LOST leaves no stuck finger");
}

static void keypad_8_moves_forward() {
	printf("-- keypad_8_moves_forward\n");
	reset("modern");
	PlayerInput in;
	// A first device (touch) is never reported; the switch to the keypad is.
	in.handleTouch(touch(InputEvent::TOUCH_BEGIN, 0, 100, 300), W, H);
	in.update(DT, W, H, true);
	in.handleTouch(touch(InputEvent::TOUCH_END, 0, 100, 300), W, H);
	fake::advanceTicks(2000);
	fake::setKey(KEY_8, true);
	PlayerCommand cmd = in.update(DT, W, H, true);
	check(cmd.forward > 0.f, "key 8 gives forward > 0");
	check(in.takeDeviceChange() == PlayerInput::Device::Keyboard, "takeDeviceChange reports Keyboard");
}

static void tilt_right_moves_right() {
	printf("-- tilt_right_moves_right\n");
	reset("accelerometer");
	PlayerInput in;
	fake::setTilt(0.f, 0.f, 9.8f);  // neutral: flat
	in.update(DT, W, H, true);
	// Measured on the 808: right side down gives y > 0 in Platform::readTilt's axes.
	fake::setTilt(0.f, 2.0f, 9.6f);
	PlayerCommand cmd;
	for (int i = 0; i < 20; ++i) {
		fake::advanceTicks(33);
		cmd = in.update(DT, W, H, true);
	}
	check(cmd.moveX > 0.f, "tilting right moves right");
	check(in.takeDeviceChange() == PlayerInput::Device::None, "first device (tilt) is not reported as a change");
}

static void reload_scheme_switches_to_classic() {
	printf("-- reload_scheme_switches_to_classic\n");
	reset("modern");
	PlayerInput in;
	in.handleTouch(touch(InputEvent::TOUCH_BEGIN, 0, 100, 300), W, H);
	fake::advanceTicks(33);
	in.handleTouch(touch(InputEvent::TOUCH_MOVE, 0, 150, 200), W, H);
	const PlayerCommand before = in.update(DT, W, H, true);
	check(before.moveX != 0.f || before.moveY != 0.f, "the finger held before the reload moves the ball");
	Config::get().set("controls.touch", "classic");
	in.reloadScheme();
	fake::advanceTicks(33);
	const PlayerCommand released = in.update(DT, W, H, true);
	check(released.moveX == 0.f && released.moveY == 0.f, "reloadScheme releases a finger that was down before the reload");
	// Classic: a one-finger swipe moves forward (up on the screen).
	in.handleTouch(touch(InputEvent::TOUCH_BEGIN, 0, 600, 350), W, H);
	fake::advanceTicks(20);
	in.handleTouch(touch(InputEvent::TOUCH_MOVE, 0, 600, 150), W, H);
	const PlayerCommand swipe = in.update(DT, W, H, true);
	check(swipe.moveY > 0.f, "a one-finger swipe moves forward in the classic scheme");
}

int main() {
	double_tap_jumps();
	focus_lost_releases_fingers();
	keypad_8_moves_forward();
	tilt_right_moves_right();
	reload_scheme_switches_to_classic();
	printf("%d failure(s)\n", failures);
	return failures ? 1 : 0;
}
