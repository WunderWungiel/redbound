#include "GameWidget.h"
#include "Platform.h"
#include <QtCore/QEvent>
#include <QtCore/QTimerEvent>
#include <QtGui/QCloseEvent>
#include <QtGui/QKeyEvent>
#include <QtGui/QMouseEvent>
#include <QtGui/QTouchEvent>
#include <stdio.h>
#ifdef Q_OS_SYMBIAN
#include <apgtask.h>
#include <coemain.h>
#include <e32std.h>
#include <w32std.h>
#endif

namespace redbound {

static Key mapKey(int qtKey) {
	switch (qtKey) {
	case Qt::Key_Up: return KEY_UP;
	case Qt::Key_Down: return KEY_DOWN;
	case Qt::Key_Left: return KEY_LEFT;
	case Qt::Key_Right: return KEY_RIGHT;
	case Qt::Key_Select:
	case Qt::Key_Return:
	case Qt::Key_Enter: return KEY_SELECT;
	case Qt::Key_Space: return KEY_SPACE;
	case Qt::Key_Backspace:
	case Qt::Key_Escape: return KEY_BACK;
	case Qt::Key_Context1:
	case Qt::Key_Menu: return KEY_MENU;
	case Qt::Key_W: return KEY_W;
	case Qt::Key_A: return KEY_A;
	case Qt::Key_S: return KEY_S;
	case Qt::Key_D: return KEY_D;
	case Qt::Key_P: return KEY_P;
	case Qt::Key_R: return KEY_R;
	case Qt::Key_0: return KEY_0;
	case Qt::Key_1: return KEY_1;
	case Qt::Key_2: return KEY_2;
	case Qt::Key_3: return KEY_3;
	case Qt::Key_4: return KEY_4;
	case Qt::Key_5: return KEY_5;
	case Qt::Key_6: return KEY_6;
	case Qt::Key_7: return KEY_7;
	case Qt::Key_8: return KEY_8;
	case Qt::Key_9: return KEY_9;
	case Qt::Key_Tab: return KEY_TAB;
	case Qt::Key_F3: return KEY_F3;
	case Qt::Key_F4: return KEY_F4;
	case Qt::Key_F5: return KEY_F5;
	case Qt::Key_F12: return KEY_F12;
	default: return KEY_NONE;
	}
}

GameWidget::GameWidget() : m_active(false), m_quitQueued(false), m_touchSeen(false), m_mouseDown(false), m_screenSaverTimer(0) {
	setAutoBufferSwap(false);
	setAttribute(Qt::WA_AcceptTouchEvents);
	setFocusPolicy(Qt::StrongFocus);
#ifdef Q_OS_SYMBIAN
	setAttribute(Qt::WA_LockLandscapeOrientation);
#endif
}

GameWidget::~GameWidget() {}

void GameWidget::takeEvents(std::vector<InputEvent>& out) {
	out.insert(out.end(), m_queue.begin(), m_queue.end());
	m_queue.clear();
}

void GameWidget::push(InputEvent::Type type, float x, float y, int finger) {
	InputEvent e;
	e.type = type;
	e.x = x;
	e.y = y;
	e.finger = finger;
	e.timeMs = Platform::instance().ticksMs();
	m_queue.push_back(e);
}

void GameWidget::pushKey(QKeyEvent* ke, bool press) {
	m_foreground.inputReceived();
	updateActive();
	const Key key = mapKey(ke->key());
	if (key == KEY_NONE) return;
	InputEvent e;
	e.type = press ? InputEvent::KEY_PRESS : InputEvent::KEY_RELEASE;
	e.key = key;
	e.repeat = ke->isAutoRepeat();
	e.timeMs = Platform::instance().ticksMs();
	m_queue.push_back(e);
}

void GameWidget::updateActive() {
	const bool active = m_foreground.active();
	if (active == m_active) return;
	m_active = active;
	printf("Window: %s\n", active ? "active" : "inactive");
	push(active ? InputEvent::FOCUS_GAINED : InputEvent::FOCUS_LOST);
	m_mouseDown = false;
}

void GameWidget::setAknForeground(bool on) {
	m_foreground.setAknForeground(on);
	updateActive();
}

void GameWidget::setVisibleOnScreen(bool on) {
	m_foreground.setVisible(on);
	updateActive();
}

void GameWidget::sendToBackground() {
	printf("Window: sending the app to the background\n");
#ifdef Q_OS_SYMBIAN
	// QWidget::showMinimized() brought up the applications menu but left the
	// game in front as far as Qt knew (Task 5 device run on the 808).
	CCoeEnv* env = CCoeEnv::Static();
	if (env) {
		TApaTask task(env->WsSession());
		task.SetWgId(env->RootWin().Identifier());
		task.SendToBackground();
	}
#else
	showMinimized();
#endif
	m_foreground.sentToBackground();
	updateActive();
}

void GameWidget::requestQuit() {
	if (m_quitQueued) return;
	m_quitQueued = true;
	printf("App: quit requested\n");
	push(InputEvent::QUIT);
}

void GameWidget::dropQueuedEvents() {
	std::vector<InputEvent> kept;
	kept.reserve(m_queue.size());
	for (size_t i = 0; i < m_queue.size(); ++i) {
		if (m_queue[i].type == InputEvent::QUIT) kept.push_back(m_queue[i]);
	}
	m_queue.swap(kept);
	m_mouseDown = false;
}

bool GameWidget::event(QEvent* e) {
	const QEvent::Type t = e->type();
	switch (t) {
	case QEvent::TouchBegin:
	case QEvent::TouchUpdate:
	case QEvent::TouchEnd: {
		m_touchSeen = true;
		m_foreground.inputReceived();
		updateActive();
		const QList<QTouchEvent::TouchPoint>& points = static_cast<QTouchEvent*>(e)->touchPoints();
		for (int i = 0; i < points.size(); ++i) {
			const QTouchEvent::TouchPoint& p = points.at(i);
			const float x = (float)p.pos().x(), y = (float)p.pos().y();
			if (p.state() & Qt::TouchPointPressed) push(InputEvent::TOUCH_BEGIN, x, y, p.id());
			else if (p.state() & Qt::TouchPointReleased) push(InputEvent::TOUCH_END, x, y, p.id());
			else if (p.state() & Qt::TouchPointMoved) push(InputEvent::TOUCH_MOVE, x, y, p.id());
		}
		e->accept();
		return true;
	}
	case QEvent::MouseButtonPress:
	case QEvent::MouseButtonDblClick:
	case QEvent::MouseMove:
	case QEvent::MouseButtonRelease: {
		// Qt synthesizes these from the primary touch point: use them only on
		// a device that never sent a touch event.
		e->accept();
		if (m_touchSeen) return true;
		QMouseEvent* me = static_cast<QMouseEvent*>(e);
		const float x = (float)me->x(), y = (float)me->y();
		if (t == QEvent::MouseButtonPress || t == QEvent::MouseButtonDblClick) {
			if (!m_mouseDown) push(InputEvent::TOUCH_BEGIN, x, y, 0);
			m_mouseDown = true;
		} else if (t == QEvent::MouseMove) {
			if (m_mouseDown) push(InputEvent::TOUCH_MOVE, x, y, 0);
		} else if (m_mouseDown) {
			push(InputEvent::TOUCH_END, x, y, 0);
			m_mouseDown = false;
		}
		return true;
	}
	case QEvent::KeyPress:
	case QEvent::KeyRelease:
		pushKey(static_cast<QKeyEvent*>(e), t == QEvent::KeyPress);
		e->accept();
		return true;
	case QEvent::WindowActivate:
	case QEvent::FocusIn:
		m_foreground.setQtActive(true);
		updateActive();
		break;
	case QEvent::WindowDeactivate:
	case QEvent::FocusOut:
		m_foreground.setQtActive(false);
		updateActive();
		break;
	default:
		break;
	}
	return QGLWidget::event(e);
}

void GameWidget::initializeGL() {
	printf("GL: %s | %s | %s\n", (const char*)glGetString(GL_VERSION), (const char*)glGetString(GL_RENDERER),
	       (const char*)glGetString(GL_VENDOR));
}

void GameWidget::resizeGL(int w, int h) {
	printf("GL: surface %dx%d\n", w, h);
	push(InputEvent::RESIZE, (float)w, (float)h);
}

void GameWidget::paintGL() {}

void GameWidget::closeEvent(QCloseEvent* e) {
	// The session ends at its next poll; main() then deletes the widget.
	e->ignore();
	requestQuit();
}

void GameWidget::setScreenSaverInhibited(bool on) {
	if (on == (m_screenSaverTimer != 0)) return;
	if (on) {
		m_screenSaverTimer = startTimer(5000);
	} else {
		killTimer(m_screenSaverTimer);
		m_screenSaverTimer = 0;
	}
}

void GameWidget::timerEvent(QTimerEvent* e) {
	if (e->timerId() != m_screenSaverTimer) {
		QGLWidget::timerEvent(e);
		return;
	}
#ifdef Q_OS_SYMBIAN
	// Only while in front: in the background it would keep the phone's
	// screen on and unlocked for the other apps.
	if (m_active) User::ResetInactivityTime();
#endif
}

}
