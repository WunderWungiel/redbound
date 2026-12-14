#include "PortMenuHost.h"
#include "ConfigModel.h"
#include "I18nModel.h"
#include "ImportModel.h"
#include "../overlay/Config.h"
#include "../platform/GameWidget.h"
#include <QtCore/QElapsedTimer>
#include <QtCore/QEvent>
#include <QtCore/QEventLoop>
#include <QtCore/QMetaObject>
#include <QtCore/QTimerEvent>
#include <QtCore/QUrl>
#include <QtCore/QVariant>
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
const char* const kImportQml = "qrc:/qml/symbian/ImportWindow.qml";

// Leaves the nested loop when Symbian asks the app to quit (End key, exit
// command, task switcher close) while the view is up. The view receives
// those commands itself, so the game widget's quitQueued() is what tells us.
// On the import screen a quit also cancels the worker and waits for it.
class QuitWatcher : public QObject {
public:
	QuitWatcher(GameWidget* game, QEventLoop* loop, ImportModel* importer = 0)
		: m_game(game), m_loop(loop), m_importer(importer), m_timer(0) {}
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
			if (m_importer) m_importer->leave();
			m_loop->quit();
		}
	}
private:
	GameWidget* m_game;
	QEventLoop* m_loop;
	ImportModel* m_importer;
	int m_timer;
};

// Keeps a close request (End key on the first-run import screen, where there
// is no GameWidget yet) from just hiding the view: cancel and finish first.
class ImportCloseWatcher : public QObject {
public:
	explicit ImportCloseWatcher(ImportModel* importer) : m_importer(importer) {}
protected:
	bool eventFilter(QObject* watched, QEvent* e) {
		(void)watched;
		if (e->type() == QEvent::Close && m_importer) {
			m_importer->leave();
			return true;
		}
		return false;
	}
private:
	ImportModel* m_importer;
};

std::string joinKeys(const std::vector<std::string>& keys) {
	std::string out;
	for (size_t i = 0; i < keys.size(); ++i) {
		if (i > 0) out += ", ";
		out += keys[i];
	}
	return out;
}

void loadSource(QDeclarativeView* view, const QUrl& url) {
	view->setSource(url);
	const QList<QDeclarativeError> errors = view->errors();
	for (int i = 0; i < errors.size(); ++i) {
		printf("Menu: QML error %s\n", errors.at(i).toString().toUtf8().constData());
	}
}

}

PortMenuHost::PortMenuHost() : m_view(0), m_config(0), m_i18n(0), m_api(0), m_game(0) {}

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
	loadSource(m_view, QUrl(QLatin1String(kMenuQml)));
}

void PortMenuHost::resetPageStack() {
	if (!m_view || !m_view->rootObject()) return;
	QMetaObject::invokeMethod(m_view->rootObject(), "reset");
}

PortMenuResult PortMenuHost::exec(GameWidget* game) {
	createView();
	m_game = game;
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

bool PortMenuHost::execImport(bool firstRun) {
	createView();
	ImportModel importer(*m_i18n, firstRun);
	m_view->rootContext()->setContextProperty("importer", &importer);
	loadSource(m_view, QUrl(QLatin1String(kImportQml)));
	m_view->showFullScreen();
	m_view->activateWindow();

	QEventLoop loop;
	QObject::connect(&importer, SIGNAL(finished(bool)), &loop, SLOT(quit()));
	QuitWatcher watcher(m_game, &loop, &importer);
	watcher.start();
	ImportCloseWatcher closeWatcher(&importer);
	m_view->installEventFilter(&closeWatcher);
	loop.exec();
	m_view->removeEventFilter(&closeWatcher);

	const bool imported = importer.imported();
	m_view->hide();
	m_view->rootContext()->setContextProperty("importer", QVariant());
	loadSource(m_view, QUrl(QLatin1String(kMenuQml)));
	Config::get().save();
	return imported;
}

}
