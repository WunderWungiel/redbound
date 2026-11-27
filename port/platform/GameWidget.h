#pragma once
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

protected:
	bool event(QEvent* e);
	void initializeGL();
	void resizeGL(int w, int h);
	void paintGL();
	void closeEvent(QCloseEvent* e);
	void timerEvent(QTimerEvent* e);

private:
	std::vector<InputEvent> m_queue;
	bool m_active;
	bool m_touchSeen;
	bool m_mouseDown;
	int m_screenSaverTimer;
	void push(InputEvent::Type type, float x = 0.f, float y = 0.f, int finger = 0);
	void pushKey(QKeyEvent* e, bool press);
	void setActive(bool active);
};

}
