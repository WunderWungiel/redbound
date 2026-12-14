#include "FrameLimiter.h"

namespace redbound {

FrameLimiter::FrameLimiter(int fps) : m_period(fps > 0 ? 1000.0 / fps : 0.0), m_last(0.0), m_started(false) {}

void FrameLimiter::setLimit(int fps) {
	m_period = fps > 0 ? 1000.0 / fps : 0.0;
	m_last = 0.0;
	m_started = false;
}

unsigned FrameLimiter::sleepMs(unsigned nowMs) {
	if (m_period <= 0.0) return 0;
	const double now = nowMs, target = m_last + m_period;
	if (!m_started || now >= target + m_period) {
		m_started = true;
		m_last = now;
		return 0;
	}
	m_last = target;
	return now < target ? (unsigned)(target - now + 0.5) : 0;
}

}
