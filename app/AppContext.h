#pragma once

namespace redbound {

class Platform;

struct AppContext {
	AppContext(Platform* p, int w, int h) : platform(p), width(w), height(h) {}
	Platform* platform;
	int width;
	int height;
};

}
