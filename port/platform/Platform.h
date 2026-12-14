#pragma once
#include "Input.h"
#include <vector>

namespace redbound {

class GameWidget;

// The app's only window onto Qt: clock, input queue, GL swap, tilt, haptics.
// No Qt types here, so the desktop tests can link a fake implementation.
class Platform {
public:
	static Platform& instance();
	void attach(GameWidget* w);
	unsigned int ticksMs() const;
	// Runs QCoreApplication::processEvents() once and appends the queued
	// events. Keeps keyDown() in step with the events it returns.
	void pollEvents(std::vector<InputEvent>& out);
	bool keyDown(Key k) const;
	void swapBuffers();
	int width() const;
	int height() const;
	bool isActive() const;
	void setTiltEnabled(bool on);
	// Accelerometer in m/s^2, in 1.2.0's unflipped landscape axis convention (measured on the 808).
	bool readTilt(float g[3]) const;
	void vibrate(float strength, int ms);
	void setScreenSaverInhibited(bool on);
	// Sends the app to the background (the menu's task switcher button).
	void minimize();
	// True if the GL context is gone: a failed swap since the last check, the
	// widget's context invalid, no current EGL context, or a context-lost
	// error. Call after returning to the foreground.
	bool contextLost();
	// Cheap per-frame test: the last swap reported a lost context or surface.
	bool swapFailed() const;
	// Makes a new GL context when the old one is gone. True if a valid
	// context is current afterwards.
	bool restoreContext();
private:
	Platform();
	~Platform();
	Platform(const Platform&);
	Platform& operator=(const Platform&);
	struct Impl;
	Impl* m;
};

}
