// Implements port/platform/Platform.h for the desktop tests. Only the parts
// PlayerInput uses do anything; the window, GL and swap calls are no-ops.
// The state lives here, not in Platform::Impl, so the fake:: controls can set it.
#include "FakePlatform.h"
#include "../../port/platform/Platform.h"

namespace redbound {

static unsigned int g_ticks = 0;
static bool g_keys[KEY_COUNT];
static bool g_hasTilt = false;
static float g_tilt[3];

struct Platform::Impl {};

Platform::Platform() : m(0) {}
Platform::~Platform() {}

Platform& Platform::instance() {
	static Platform p;
	return p;
}

void Platform::attach(GameWidget*) {}
unsigned int Platform::ticksMs() const { return g_ticks; }
void Platform::pollEvents(std::vector<InputEvent>&) {}
bool Platform::keyDown(Key k) const { return k > KEY_NONE && k < KEY_COUNT && g_keys[k]; }
void Platform::swapBuffers() {}
int Platform::width() const { return 800; }
int Platform::height() const { return 480; }
bool Platform::isActive() const { return true; }
void Platform::setTiltEnabled(bool) {}

bool Platform::readTilt(float g[3]) const {
	if (!g_hasTilt) return false;
	for (int c = 0; c < 3; ++c) g[c] = g_tilt[c];
	return true;
}

void Platform::vibrate(float, int) {}
void Platform::setScreenSaverInhibited(bool) {}
void Platform::minimize() {}

namespace fake {

void setTicks(unsigned int ms) { g_ticks = ms; }
void advanceTicks(unsigned int ms) { g_ticks += ms; }
void setKey(Key k, bool down) {
	if (k > KEY_NONE && k < KEY_COUNT) g_keys[k] = down;
}
void releaseAllKeys() {
	for (int i = 0; i < KEY_COUNT; ++i) g_keys[i] = false;
}
void setTilt(float x, float y, float z) {
	g_tilt[0] = x;
	g_tilt[1] = y;
	g_tilt[2] = z;
	g_hasTilt = true;
}
void clearTilt() { g_hasTilt = false; }

}
}
