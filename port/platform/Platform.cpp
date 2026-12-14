#include "Platform.h"
#include "GameWidget.h"
#include <QtCore/QCoreApplication>
#include <QtCore/QElapsedTimer>
#include <QtCore/QEventLoop>
#include <QtCore/QTimer>
#include <QtOpenGL/QGLContext>
#include <EGL/egl.h>
#include <QAccelerometer>
#include <QFeedbackHapticsEffect>
#include <stdio.h>
#include <unistd.h>

QTM_USE_NAMESPACE

namespace redbound {

struct Platform::Impl {
	Impl() : widget(0), accelerometer(0), haptics(0), swapFailed(false), lastSwapError(EGL_SUCCESS) {
		clock.start();
		for (int i = 0; i < KEY_COUNT; ++i) keys[i] = false;
	}
	GameWidget* widget;
	QElapsedTimer clock;
	bool keys[KEY_COUNT];
	QAccelerometer* accelerometer;
	QFeedbackHapticsEffect* haptics;
	bool swapFailed;
	EGLint lastSwapError;
};

Platform& Platform::instance() {
	static Platform p;
	return p;
}

Platform::Platform() : m(new Impl) {}

Platform::~Platform() {
	delete m->accelerometer;
	delete m->haptics;
	delete m;
}

void Platform::attach(GameWidget* w) {
	m->widget = w;
	if (w) w->makeCurrent();
}

unsigned int Platform::ticksMs() const { return (unsigned int)m->clock.elapsed(); }

void Platform::pollEvents(std::vector<InputEvent>& out) {
	if (m->widget && !m->widget->active()) {
		// In the background: sleep in the event loop until an event comes,
		// or 100 ms at most. Not QEventLoop::exec(): after the End key Qt calls
		// exit(), and on the 808 every later exec() then returned -1 at once.
		const qint64 start = m->clock.elapsed();
		QTimer wake;
		wake.setSingleShot(true);
		wake.start(100);
		QCoreApplication::processEvents(QEventLoop::WaitForMoreEvents);
		// If the wait returns at once (Qt's quit flag set by an exit we
		// did not catch), don't spin.
		if (m->clock.elapsed() - start < 5) usleep(50000);
	}
	QCoreApplication::processEvents();
	if (!m->widget) return;
	const size_t first = out.size();
	m->widget->takeEvents(out);
	for (size_t i = first; i < out.size(); ++i) {
		const InputEvent& e = out[i];
		if (e.type == InputEvent::KEY_PRESS || e.type == InputEvent::KEY_RELEASE) {
			if (e.key > KEY_NONE && e.key < KEY_COUNT) m->keys[e.key] = e.type == InputEvent::KEY_PRESS;
		} else if (e.type == InputEvent::FOCUS_LOST) {
			// Releases can go to another app while we are in the background.
			for (int k = 0; k < KEY_COUNT; ++k) m->keys[k] = false;
		}
	}
}

bool Platform::keyDown(Key k) const { return k > KEY_NONE && k < KEY_COUNT && m->keys[k]; }

void Platform::swapBuffers() {
	if (!m->widget) return;
	m->widget->swapBuffers();
	const EGLint error = eglGetError();
	if (error != EGL_SUCCESS && error != m->lastSwapError) printf("GL: swap failed, EGL error 0x%x\n", (unsigned)error);
	m->lastSwapError = error;
	if (error == EGL_CONTEXT_LOST || error == EGL_BAD_CONTEXT || error == EGL_BAD_SURFACE) m->swapFailed = true;
}

bool Platform::swapFailed() const { return m->swapFailed; }

int Platform::width() const { return m->widget ? m->widget->width() : 0; }

int Platform::height() const { return m->widget ? m->widget->height() : 0; }

bool Platform::isActive() const { return m->widget && m->widget->active(); }

void Platform::setTiltEnabled(bool on) {
	if (on && !m->accelerometer) {
		m->accelerometer = new QAccelerometer;
		const bool started = m->accelerometer->start();
		printf("Tilt: accelerometer %s\n", started ? "started" : "not available");
	} else if (!on && m->accelerometer) {
		m->accelerometer->stop();
		delete m->accelerometer;
		m->accelerometer = 0;
		printf("Tilt: accelerometer stopped\n");
	}
}

bool Platform::readTilt(float g[3]) const {
	if (!m->accelerometer || !m->accelerometer->isActive()) return false;
	QAccelerometerReading* r = m->accelerometer->reading();
	if (!r) return false;
	// Measured on the 808: the natural (portrait) axes in our locked landscape are
	// already the unflipped landscape convention 1.2.0's tilt maths expects.
	g[0] = (float)r->x();
	g[1] = (float)r->y();
	g[2] = (float)r->z();
	return true;
}

void Platform::vibrate(float strength, int ms) {
	if (!m->haptics) m->haptics = new QFeedbackHapticsEffect;
	float intensity = strength;
	if (intensity < 0.2f) intensity = 0.2f;
	if (intensity > 1.f) intensity = 1.f;
	m->haptics->stop();
	m->haptics->setDuration(ms);
	m->haptics->setIntensity(intensity);
	m->haptics->start();
}

void Platform::setScreenSaverInhibited(bool on) {
	if (m->widget) m->widget->setScreenSaverInhibited(on);
}

void Platform::minimize() {
	if (m->widget) m->widget->sendToBackground();
}

bool Platform::contextLost() {
	if (!m->widget) return false;
	const bool swapFailed = m->swapFailed;
	m->swapFailed = false;
	const bool valid = m->widget->isValid();
	if (valid) m->widget->makeCurrent();
	const bool current = eglGetCurrentContext() != EGL_NO_CONTEXT;
	const EGLint eglError = eglGetError();
	const GLenum glError = glGetError();
	// GL_CONTEXT_LOST from KHR_robustness; not in the GLES 2.0 headers.
	const bool lost = swapFailed || !valid || !current || eglError == EGL_CONTEXT_LOST || glError == 0x0507;
	if (lost) {
		printf("GL: context check: swap failed %d, widget context valid %d, EGL context current %d, EGL error 0x%x, GL error 0x%x\n",
		       swapFailed ? 1 : 0, valid ? 1 : 0, current ? 1 : 0, (unsigned)eglError, (unsigned)glError);
	}
	return lost;
}

bool Platform::restoreContext() {
	if (!m->widget) return false;
	if (!m->widget->isValid()) {
		printf("GL: making a new context\n");
		m->widget->setContext(new QGLContext(m->widget->format()));
	}
	m->widget->makeCurrent();
	const bool ok = m->widget->isValid() && eglGetCurrentContext() != EGL_NO_CONTEXT;
	printf("GL: context %s\n", ok ? "ready" : "still missing");
	return ok;
}

}
