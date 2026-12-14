#pragma once
#include "PortMenuApi.h"

class QDeclarativeView;

namespace redbound {

class ConfigModel;
class I18nModel;
class GameWidget;

// Owns the one QDeclarativeView used by the port menu (and later the import
// screen). The view is created on first use and kept for the session. exec()
// shows it over the hidden game widget and blocks in a QEventLoop until the
// QML closes it or the app is asked to quit.
class PortMenuHost {
public:
	static PortMenuHost& instance();
	// Shows the menu over the game and blocks until it closes. Audio is the
	// caller's: it stays paused. Saves the config before returning.
	PortMenuResult exec(GameWidget* game);

private:
	PortMenuHost();
	PortMenuHost(const PortMenuHost&);
	PortMenuHost& operator=(const PortMenuHost&);
	void createView();
	void resetPageStack();

	QDeclarativeView* m_view;
	ConfigModel* m_config;
	I18nModel* m_i18n;
	PortMenuApi* m_api;
};

}
