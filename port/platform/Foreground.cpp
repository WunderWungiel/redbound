#include "Foreground.h"

namespace redbound {

// A signal coming back (false -> true) means the window was really away and
// has returned, which also ends a task switcher send.

void Foreground::setQtActive(bool on) {
	if (on && !m_qtActive) m_sentBack = false;
	m_qtActive = on;
}

void Foreground::setAknForeground(bool on) {
	if (on && !m_aknForeground) m_sentBack = false;
	m_aknForeground = on;
}

void Foreground::setVisible(bool on) {
	if (on && !m_visible) m_sentBack = false;
	m_visible = on;
}

}
