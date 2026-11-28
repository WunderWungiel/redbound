#pragma once

namespace redbound {

// Whether the game window is in front, from every signal Symbian gives: Qt's
// WindowActivate/Deactivate, Avkon's full-or-partial foreground events, the
// window's visibility events, and the menu's task switcher button. Each
// signal comes in pairs, so the window is active only while none of them says
// it is away. No Qt types, so the desktop tests can use it.
class Foreground {
public:
	Foreground() : m_qtActive(false), m_aknForeground(true), m_visible(true), m_sentBack(false) {}
	void setQtActive(bool on);
	void setAknForeground(bool on);
	void setVisible(bool on);
	// The task switcher button sent the app back. Qt may not report it
	// (Task 5 device run), so it counts as away until any signal returns
	// or a touch or key reaches the window.
	void sentToBackground() { m_sentBack = true; }
	void inputReceived() { m_sentBack = false; }
	bool active() const { return m_qtActive && m_aknForeground && m_visible && !m_sentBack; }

private:
	bool m_qtActive;
	bool m_aknForeground;
	bool m_visible;
	bool m_sentBack;
};

}
