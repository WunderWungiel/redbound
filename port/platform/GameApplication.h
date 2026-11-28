#pragma once
#include <QtGui/QApplication>

namespace redbound {

class GameWidget;

// The QApplication, with a Symbian event filter that turns what Avkon tells
// the app into GameWidget calls: the End key and exit commands become QUIT
// (Task 0 FINDINGS: no QEvent::Close arrives, and Qt's own answer, exit(),
// does nothing without exec()), foreground and visibility changes pause the
// game. Without a widget (the import page) Qt's default handling runs.
class GameApplication : public QApplication {
public:
	GameApplication(int& argc, char** argv);
	void setGameWidget(GameWidget* w) { m_widget = w; }
#ifdef Q_OS_SYMBIAN
	bool symbianEventFilter(const QSymbianEvent* event);
#endif

private:
	GameWidget* m_widget;
};

}
