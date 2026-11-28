#include "GameApplication.h"
#include "GameWidget.h"
#include <stdio.h>
#ifdef Q_OS_SYMBIAN
#include <QtGui/QSymbianEvent>
#include <AknDef.h>
#include <avkon.hrh>
#include <eikon.hrh>
#include <w32std.h>
#endif

namespace redbound {

GameApplication::GameApplication(int& argc, char** argv) : QApplication(argc, argv), m_widget(0) {}

#ifdef Q_OS_SYMBIAN
bool GameApplication::symbianEventFilter(const QSymbianEvent* event) {
	if (m_widget && event->type() == QSymbianEvent::CommandEvent) {
		const int command = event->command();
		printf("Symbian: command 0x%x\n", command);
		if (command == EEikCmdExit || command == EAknCmdExit || command == EAknSoftkeyExit) {
			// Swallowed: Qt would call exit(), which leaves every later
			// QEventLoop::exec() returning at once. The session quits instead.
			m_widget->requestQuit();
			return true;
		}
	} else if (m_widget && event->type() == QSymbianEvent::WindowServerEvent) {
		const TWsEvent* ws = event->windowServerEvent();
		const TInt type = ws->Type();
		if (type == KAknUidValueEndKeyCloseEvent || type == KAknShutOrHideApp) {
			printf("Symbian: %s\n", type == KAknShutOrHideApp ? "shut or hide" : "End key");
			m_widget->requestQuit();
		} else if (type == KAknFullOrPartialForegroundLost || type == KAknFullOrPartialForegroundGained) {
			const bool gained = type == KAknFullOrPartialForegroundGained;
			printf("Symbian: foreground %s\n", gained ? "gained" : "lost");
			m_widget->setAknForeground(gained);
		} else if (type == EEventWindowVisibilityChanged && ws->Handle() == (TUint32)m_widget->winId()) {
			const TUint flags = ws->VisibilityChanged()->iFlags;
			const bool visible = !(flags & TWsVisibilityChangedEvent::ENotVisible);
			printf("Symbian: window %s (0x%x)\n", visible ? "visible" : "not visible", (unsigned)flags);
			m_widget->setVisibleOnScreen(visible);
		}
	}
	return QApplication::symbianEventFilter(event);
}
#endif

}
