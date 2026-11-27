#include "Platform.h"
#include "GameWidget.h"
#include <QtCore/QCoreApplication>
#include <QtCore/QElapsedTimer>
#include <QAccelerometer>
#include <QFeedbackHapticsEffect>
#include <stdio.h>
#include <unistd.h>

QTM_USE_NAMESPACE

namespace redbound {

struct Platform::Impl {
	Impl() : widget(0), accelerometer(0), haptics(0) {
		clock.start();
		for (int i = 0; i < KEY_COUNT; ++i) keys[i] = false;
	}
	GameWidget* widget;
	QElapsedTimer clock;
	bool keys[KEY_COUNT];
	QAccelerometer* accelerometer;
	QFeedbackHapticsEffect* haptics;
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
	// While in the background, don't spin: about 20 polls per second.
	if (m->widget && !m->widget->active()) usleep(50000);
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
	if (m->widget) m->widget->swapBuffers();
}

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
	// Task 0 FINDINGS: the natural (portrait) axes in our locked landscape are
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
	if (m->widget) m->widget->showMinimized();
}

}
