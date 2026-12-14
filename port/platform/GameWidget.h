#pragma once
#include "Foreground.h"
#include "Input.h"
#include <QtOpenGL/QGLWidget>
#include <vector>

namespace redbound {

// Full-screen GLES2 surface. Turns Qt's touch, mouse, key, focus, resize and
// close events into InputEvents, which Platform::pollEvents drains. Nothing is
// drawn from paintGL: the game loop draws and calls swapBuffers itself.
class GameWidget : public QGLWidget {
public:
	GameWidget();
	~GameWidget();
	void takeEvents(std::vector<InputEvent>& out);
	bool active() const { return m_active; }
	void setScreenSaverInhibited(bool on);
	// Symbian signals forwarded by GameApplication::symbianEventFilter.
	void setAknForeground(bool on);
	void setVisibleOnScreen(bool on);
	// The menu's task switcher button: sends the app to the background.
	void sendToBackground();
	// Ends the session at its next poll (End key, exit command, task switcher close).
	void requestQuit();
	// A quit was requested (End key, exit command, task switcher close).
	bool quitQueued() const { return m_quitQueued; }
	// Drops everything queued except QUIT (e.g. focus changes from showing a
	// menu over the game) and resets the mouse state, as FOCUS_LOST does.
	void dropQueuedEvents();

protected:
	bool event(QEvent* e);
	void initializeGL();
	void resizeGL(int w, int h);
	void paintGL();
	void closeEvent(QCloseEvent* e);
	void timerEvent(QTimerEvent* e);

private:
	std::vector<InputEvent> m_queue;
	Foreground m_foreground;
	bool m_active;
	bool m_quitQueued;
	bool m_touchSeen;
	bool m_mouseDown;
	int m_screenSaverTimer;
	void push(InputEvent::Type type, float x = 0.f, float y = 0.f, int finger = 0);
	void pushKey(QKeyEvent* e, bool press);
	void updateActive();
};

}
