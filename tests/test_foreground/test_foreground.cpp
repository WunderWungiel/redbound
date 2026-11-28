// Foreground combines the signals Symbian gives about the game window being
// in front. Task 0 FINDINGS and the Task 5 device run: Qt's WindowActivate /
// WindowDeactivate alone are not enough (the task switcher button left the
// game "active"; after some returns the window was active but not on screen).
#include "Foreground.h"
#include <cstdio>

using namespace redbound;

static int failures = 0;

static void expect(bool got, bool want, const char* what) {
	const bool ok = got == want;
	printf("%s %s\n", ok ? "ok  " : "FAIL", what);
	if (!ok) ++failures;
}

int main() {
	{
		Foreground f;
		expect(f.active(), false, "starts inactive until Qt activates the window");
		f.setQtActive(true);
		expect(f.active(), true, "Qt activation alone makes it active");
		f.setQtActive(false);
		expect(f.active(), false, "Qt deactivation makes it inactive");
	}
	{
		Foreground f;
		f.setQtActive(true);
		f.setAknForeground(false);
		expect(f.active(), false, "Avkon foreground lost while Qt still says active: inactive");
		f.setAknForeground(true);
		expect(f.active(), true, "Avkon foreground gained again: active");
	}
	{
		Foreground f;
		f.setQtActive(true);
		f.setVisible(false);
		expect(f.active(), false, "window not visible while Qt says active: inactive");
		f.setVisible(true);
		expect(f.active(), true, "window visible again: active");
	}
	{
		Foreground f;
		f.setQtActive(true);
		f.setQtActive(false);
		f.setAknForeground(false);
		f.setQtActive(true);
		expect(f.active(), false, "Qt activates before Avkon foreground returns: still inactive");
		f.setAknForeground(true);
		expect(f.active(), true, "then Avkon foreground returns: active");
	}
	{
		Foreground f;
		f.setQtActive(true);
		f.sentToBackground();
		expect(f.active(), false, "task switcher button: inactive although no other signal came");
		f.setQtActive(true);
		expect(f.active(), false, "a repeated Qt activation without a deactivation does not undo it");
		f.inputReceived();
		expect(f.active(), true, "a touch or key reaching the window means it is in front again");
	}
	{
		Foreground f;
		f.setQtActive(true);
		f.sentToBackground();
		f.setQtActive(false);
		f.setQtActive(true);
		expect(f.active(), true, "task switcher button, then a real deactivate and activate: active");
	}
	{
		Foreground f;
		f.setQtActive(true);
		f.sentToBackground();
		f.setAknForeground(false);
		f.setAknForeground(true);
		expect(f.active(), true, "task switcher button, then Avkon foreground lost and gained: active");
	}
	{
		Foreground f;
		f.setQtActive(true);
		f.setVisible(false);
		f.inputReceived();
		expect(f.active(), false, "input does not override a not-visible window (only the task switcher send)");
	}
	printf("%d failures\n", failures);
	return failures ? 1 : 0;
}
