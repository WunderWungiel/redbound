#include "PortMenuHost.h"
#include "ConfigModel.h"
#include "I18nModel.h"
#include "../overlay/Config.h"
#include "../platform/GameWidget.h"
#include <QtCore/QElapsedTimer>
#include <QtCore/QEventLoop>
#include <QtCore/QMetaObject>
#include <QtCore/QTimerEvent>
#include <QtCore/QUrl>
#include <QtDeclarative/QDeclarativeContext>
#include <QtDeclarative/QDeclarativeError>
#include <QtDeclarative/QDeclarativeView>
#include <QtGui/QGraphicsObject>
#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

namespace redbound {

namespace {

const char* const kMenuQml = "qrc:/qml/symbian/PortMenu.qml";

// Leaves the nested loop when Symbian asks the app to quit (End key, exit
// command, task switcher close) while the view is up. The menu view receives
// those commands itself, so the game widget's quitQueued() is what tells us.
class QuitWatcher : public QObject {
public:
	QuitWatcher(GameWidget* game, QEventLoop* loop) : m_game(game), m_loop(loop), m_timer(0) {}
	void start() { m_timer = startTimer(100); }
protected:
	void timerEvent(QTimerEvent* e) {
		if (e->timerId() != m_timer) {
			QObject::timerEvent(e);
			return;
		}
		if (m_game && m_game->quitQueued()) {
			killTimer(m_timer);
			m_timer = 0;
			m_loop->quit();
		}
	}
private:
	GameWidget* m_game;
	QEventLoop* m_loop;
	int m_timer;
};

std::string joinKeys(const std::vector<std::string>& keys) {
	std::string out;
	for (size_t i = 0; i < keys.size(); ++i) {
		if (i > 0) out += ", ";
		out += keys[i];
	}
	return out;
}

}

PortMenuHost::PortMenuHost() : m_view(0), m_config(0), m_i18n(0), m_api(0) {}

PortMenuHost& PortMenuHost::instance() {
	static PortMenuHost host;
	return host;
}

void PortMenuHost::createView() {
	if (m_view) return;
	m_view = new QDeclarativeView;
#ifdef Q_OS_SYMBIAN
	m_view->setAttribute(Qt::WA_LockLandscapeOrientation);
#endif
	m_view->setResizeMode(QDeclarativeView::SizeRootObjectToView);
	m_config = new ConfigModel(Config::get(), m_view);
	m_i18n = new I18nModel(Config::get(), m_view);
	m_api = new PortMenuApi(m_view);
	m_view->rootContext()->setContextProperty("config", m_config);
	m_view->rootContext()->setContextProperty("i18n", m_i18n);
	m_view->rootContext()->setContextProperty("portMenu", m_api);
	m_view->setSource(QUrl(QLatin1String(kMenuQml)));
	const QList<QDeclarativeError> errors = m_view->errors();
	for (int i = 0; i < errors.size(); ++i) {
		printf("Menu: QML error %s\n", errors.at(i).toString().toUtf8().constData());
	}
}

void PortMenuHost::resetPageStack() {
	if (!m_view || !m_view->rootObject()) return;
	QMetaObject::invokeMethod(m_view->rootObject(), "reset");
}

PortMenuResult PortMenuHost::exec(GameWidget* game) {
	createView();
	m_config->clearChanges();
	m_api->reset();
	const std::string languageBefore = Config::get().str("general.language", "auto");
	resetPageStack();

	if (game) game->hide();
	m_view->showFullScreen();
	m_view->activateWindow();

	QElapsedTimer openTimer;
	openTimer.start();
	printf("Menu: open\n");

	QEventLoop loop;
	QObject::connect(m_api, SIGNAL(closeRequested()), &loop, SLOT(quit()));
	QuitWatcher watcher(game, &loop);
	watcher.start();
	loop.exec();
	if (game && game->quitQueued()) m_api->m_result.quit = true;

	std::vector<std::string> changed = m_config->changedKeys();
	if (Config::get().str("general.language", "auto") != languageBefore) changed.push_back("general.language");
	std::sort(changed.begin(), changed.end());
	m_api->m_result.changedKeys = changed;

	const qint64 openMs = openTimer.elapsed();
	m_view->hide();
	if (game) {
		game->showFullScreen();
		game->activateWindow();
		game->dropQueuedEvents();
	}
	Config::get().save();
	printf("Menu: closed after %lld ms, changed %s\n", (long long)openMs, changed.empty() ? "none" : joinKeys(changed).c_str());
	return m_api->result();
}

}
