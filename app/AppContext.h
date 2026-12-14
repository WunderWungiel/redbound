#pragma once

namespace redbound {

class Platform;
class GameWidget;

struct AppContext {
	AppContext(Platform* p, int w, int h) : platform(p), width(w), height(h), widget(0) {}
	Platform* platform;
	int width;
	int height;
	GameWidget* widget;
};

}
