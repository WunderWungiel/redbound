#pragma once

namespace redbound {

enum Key {
	KEY_NONE, KEY_UP, KEY_DOWN, KEY_LEFT, KEY_RIGHT, KEY_SELECT, KEY_SPACE, KEY_BACK, KEY_MENU,
	KEY_W, KEY_A, KEY_S, KEY_D, KEY_P, KEY_R, KEY_0, KEY_1, KEY_2, KEY_3, KEY_4, KEY_5, KEY_6, KEY_7,
	KEY_8, KEY_9, KEY_TAB, KEY_F3, KEY_F4, KEY_F5, KEY_F12, KEY_COUNT
};

struct InputEvent {
	enum Type { KEY_PRESS, KEY_RELEASE, TOUCH_BEGIN, TOUCH_MOVE, TOUCH_END, FOCUS_LOST, FOCUS_GAINED, RESIZE, QUIT };
	InputEvent() : type(QUIT), key(KEY_NONE), repeat(false), finger(0), x(0.f), y(0.f), timeMs(0) {}
	Type type;
	Key key;
	bool repeat;
	int finger;
	float x, y;  // pixels of the GL surface; for RESIZE the new width and height
	unsigned int timeMs;
};

}
