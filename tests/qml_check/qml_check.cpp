// QML load check for the port menu (plan 2026-12-14, Task 2).
// Run with the Qt Simulator's Qt 4.7.4 (check_qml.bat): it has the
// com.nokia.symbian 1.1 QML components. Loads every .qml in qml.qrc, creates
// PortMenu.qml in a hidden QDeclarativeView and pushes each section page. Fails
// on any QML warning or component error, on a Page without the landscape lock,
// on an i18n key missing from en.lang, and on a .qml file left out of qml.qrc.
#include "Config.h"
#include "ConfigModel.h"
#include "I18nModel.h"
#include "ImportModel.h"
#include "PortMenuApi.h"
#include <QtCore/QDir>
#include <QtCore/QDirIterator>
#include <QtCore/QFile>
#include <QtCore/QObject>
#include <QtCore/QRegExp>
#include <QtCore/QSet>
#include <QtCore/QString>
#include <QtCore/QStringList>
#include <QtCore/QTextStream>
#include <QtCore/QUrl>
#include <QtCore/QVariant>
#include <QtDeclarative/QDeclarativeComponent>
#include <QtDeclarative/QDeclarativeContext>
#include <QtDeclarative/QDeclarativeEngine>
#include <QtDeclarative/QDeclarativeError>
#include <QtDeclarative/QDeclarativeExpression>
#include <QtDeclarative/QDeclarativeView>
#include <QtGui/QApplication>
#include <QtGui/QGraphicsObject>
#include <cstdio>

using namespace redbound;

static int g_failures = 0;
static int g_warnings = 0;

static void fail(const QString& what) {
	printf("FAIL %s\n", what.toUtf8().constData());
	++g_failures;
}

static void messageHandler(QtMsgType type, const char* msg) {
	const char* level = "debug";
	if (type == QtWarningMsg) {
		level = "warning";
		++g_warnings;
	} else if (type == QtCriticalMsg) {
		level = "critical";
		++g_warnings;
	} else if (type == QtFatalMsg) {
		level = "fatal";
		++g_warnings;
	}
	printf("qml %s: %s\n", level, msg);
	if (type == QtFatalMsg) abort();
}

static QString readFile(const QString& path) {
	QFile f(path);
	if (!f.open(QIODevice::ReadOnly)) return QString();
	return QString::fromUtf8(f.readAll());
}

// Replaces comments and the contents of strings with spaces (newlines kept),
// so braces and "Page {" in text do not confuse the static checks.
static QString sanitizeQml(const QString& s) {
	QString out;
	out.reserve(s.size());
	bool inLine = false;
	bool inBlock = false;
	bool inString = false;
	QChar quote;
	for (int i = 0; i < s.size(); ++i) {
		const QChar c = s.at(i);
		const QChar next = i + 1 < s.size() ? s.at(i + 1) : QChar();
		if (inLine) {
			if (c == '\n') {
				inLine = false;
				out += c;
			} else {
				out += ' ';
			}
			continue;
		}
		if (inBlock) {
			if (c == '*' && next == '/') {
				inBlock = false;
				out += "  ";
				++i;
			} else {
				out += c == '\n' ? c : QChar(' ');
			}
			continue;
		}
		if (inString) {
			if (c == '\\' && next != QChar()) {
				out += "  ";
				++i;
			} else if (c == quote) {
				inString = false;
				out += c;
			} else {
				out += c == '\n' ? c : QChar(' ');
			}
			continue;
		}
		if (c == '/' && next == '/') {
			inLine = true;
			out += "  ";
			++i;
		} else if (c == '/' && next == '*') {
			inBlock = true;
			out += "  ";
			++i;
		} else if (c == '"' || c == '\'') {
			inString = true;
			quote = c;
			out += c;
		} else {
			out += c;
		}
	}
	return out;
}

static int matchingBrace(const QString& s, int open) {
	int depth = 0;
	for (int i = open; i < s.size(); ++i) {
		if (s.at(i) == '{') ++depth;
		else if (s.at(i) == '}') {
			--depth;
			if (depth == 0) return i;
		}
	}
	return -1;
}

// Text directly inside the block, with nested { ... } blocks left out.
static QString topLevelText(const QString& s, int open, int close) {
	QString out;
	int depth = 0;
	for (int i = open + 1; i < close; ++i) {
		const QChar c = s.at(i);
		if (c == '{') {
			++depth;
			continue;
		}
		if (c == '}') {
			--depth;
			continue;
		}
		if (depth == 0) out += c;
	}
	return out;
}

static void checkOrientationLock(const QString& relative, const QString& text) {
	const QString clean = sanitizeQml(text);
	const QRegExp pageRe("\\bPage\\s*\\{");
	const QRegExp lockRe("orientationLock\\s*:\\s*PageOrientation\\.LockLandscape");
	int pos = 0;
	while ((pos = pageRe.indexIn(clean, pos)) != -1) {
		const int open = clean.indexOf('{', pos);
		const int close = matchingBrace(clean, open);
		if (close < 0) {
			fail(QString("%1: a Page block has no closing brace").arg(relative));
			return;
		}
		const QString own = topLevelText(clean, open, close);
		if (lockRe.indexIn(own) < 0) fail(QString("%1: Page without orientationLock: PageOrientation.LockLandscape").arg(relative));
		pos = open + 1;
	}
}

static void checkI18nKeys(const QString& relative, const QString& text, const QSet<QString>& englishKeys) {
	const QRegExp keyRe("i18n\\.tf?\\(\"([a-z_.]+)\"");
	int pos = 0;
	while ((pos = keyRe.indexIn(text, pos)) != -1) {
		const QString key = keyRe.cap(1);
		if (!englishKeys.contains(key)) fail(QString("%1: i18n key %2 is not in assets/lang/en.lang").arg(relative).arg(key));
		pos += keyRe.matchedLength();
	}
}

static QSet<QString> loadEnglishKeys() {
	QSet<QString> keys;
	const QString text = readFile(QString::fromUtf8(REDBOUND_LANG_DIR) + "/en.lang");
	if (text.isEmpty()) {
		fail("could not read assets/lang/en.lang");
		return keys;
	}
	const QStringList lines = text.split('\n');
	for (int i = 0; i < lines.size(); ++i) {
		const QString line = lines.at(i).trimmed();
		if (line.isEmpty() || line.startsWith('#')) continue;
		const int eq = line.indexOf('=');
		if (eq <= 0) continue;
		keys.insert(line.left(eq).trimmed());
	}
	return keys;
}

static QStringList relativeQmlFiles(const QString& root) {
	QStringList files;
	QDirIterator it(root, QStringList() << "*.qml", QDir::Files, QDirIterator::Subdirectories);
	while (it.hasNext()) {
		const QString path = it.next();
		files.append(path.mid(root.size() + 1));
	}
	files.sort();
	return files;
}

static void staticChecks() {
	printf("-- static checks\n");
	const QString sourceRoot = QString::fromUtf8(REDBOUND_SOURCE_DIR);
	const QString qmlRoot = sourceRoot + "/qml";
	const QSet<QString> englishKeys = loadEnglishKeys();
	const QStringList sourceFiles = relativeQmlFiles(qmlRoot);
	if (sourceFiles.isEmpty()) {
		fail(QString("no .qml files found under %1").arg(qmlRoot));
		return;
	}
	QStringList resourceFiles;
	QDirIterator resIt(":/qml", QStringList() << "*.qml", QDir::Files, QDirIterator::Subdirectories);
	while (resIt.hasNext()) {
		const QString path = resIt.next();
		resourceFiles.append(path.mid(QString(":/qml/").size()));
	}
	resourceFiles.sort();
	for (int i = 0; i < sourceFiles.size(); ++i) {
		const QString relative = sourceFiles.at(i);
		const QString full = qmlRoot + "/" + relative;
		const QString text = readFile(full);
		if (text.isEmpty()) {
			fail(QString("could not read %1").arg(full));
			continue;
		}
		checkOrientationLock("qml/" + relative, text);
		checkI18nKeys("qml/" + relative, text, englishKeys);
		if (!resourceFiles.contains(relative)) fail(QString("qml/%1 is not in qml.qrc").arg(relative));
	}
	for (int i = 0; i < resourceFiles.size(); ++i) {
		if (!sourceFiles.contains(resourceFiles.at(i))) fail(QString("qml.qrc lists %1 but the file is missing").arg(resourceFiles.at(i)));
	}
	printf("checked %d QML files, %d i18n keys\n", sourceFiles.size(), englishKeys.size());
}

static void reportErrors(const QString& what, const QList<QDeclarativeError>& errors) {
	for (int i = 0; i < errors.size(); ++i) fail(QString("%1: %2").arg(what).arg(errors.at(i).toString()));
}

static void checkComponent(QDeclarativeEngine& engine, const QUrl& url) {
	QDeclarativeComponent component(&engine, url);
	if (component.isError()) {
		reportErrors(url.toString(), component.errors());
		return;
	}
	if (!component.isReady()) {
		fail(QString("%1: component is not ready").arg(url.toString()));
		return;
	}
	QObject* object = component.beginCreate(engine.rootContext());
	if (!object) {
		reportErrors(url.toString(), component.errors());
		fail(QString("%1: create() returned null").arg(url.toString()));
		return;
	}
	// The rows have no default key (the page always passes one); give the
	// standalone instantiation a valid key so ConfigModel stays quiet.
	if (object->property("key").isValid()) object->setProperty("key", "audio.volume");
	component.completeCreate();
	delete object;
}

static void runtimeChecks() {
	printf("-- QML load check\n");
	Config config;
	config.set("general.language", "en");
	ConfigModel configModel(config);
	I18nModel i18nModel(config);
	PortMenuApi api;
	ImportModel importModel(i18nModel, true);

	QDeclarativeEngine engine;
	QDeclarativeContext* context = engine.rootContext();
	context->setContextProperty("config", &configModel);
	context->setContextProperty("i18n", &i18nModel);
	context->setContextProperty("portMenu", &api);
	context->setContextProperty("importer", &importModel);

	QStringList urls;
	QDirIterator it(":/qml", QStringList() << "*.qml", QDir::Files, QDirIterator::Subdirectories);
	while (it.hasNext()) urls.append(it.next());
	urls.sort();
	for (int i = 0; i < urls.size(); ++i) checkComponent(engine, QUrl("qrc" + urls.at(i)));

	QDeclarativeView view;
	view.setResizeMode(QDeclarativeView::SizeRootObjectToView);
	view.resize(640, 360);
	view.rootContext()->setContextProperty("config", &configModel);
	view.rootContext()->setContextProperty("i18n", &i18nModel);
	view.rootContext()->setContextProperty("portMenu", &api);
	view.rootContext()->setContextProperty("importer", &importModel);
	view.setSource(QUrl("qrc:/qml/symbian/PortMenu.qml"));
	reportErrors("PortMenu.qml", view.errors());
	QObject* root = view.rootObject();
	if (!root) {
		fail("PortMenu.qml: no root object");
		return;
	}
	for (int i = 0; i < 6; ++i) {
		QDeclarativeExpression open(view.rootContext(), root, QString("openSection(%1)").arg(i));
		open.evaluate();
		if (open.hasError()) fail(QString("openSection(%1): %2").arg(i).arg(open.error().toString()));
		QCoreApplication::processEvents();
		QDeclarativeExpression depth(view.rootContext(), root, "pageStack.depth");
		const QVariant depthValue = depth.evaluate();
		if (depth.hasError()) fail(QString("pageStack.depth: %1").arg(depth.error().toString()));
		else if (depthValue.toInt() != 2) fail(QString("openSection(%1): page stack depth is %2, want 2").arg(i).arg(depthValue.toInt()));
		QDeclarativeExpression reset(view.rootContext(), root, "reset()");
		reset.evaluate();
		if (reset.hasError()) fail(QString("reset(): %1").arg(reset.error().toString()));
		QCoreApplication::processEvents();
	}
	view.setSource(QUrl());

	QDeclarativeView importView;
	importView.setResizeMode(QDeclarativeView::SizeRootObjectToView);
	importView.resize(640, 360);
	importView.rootContext()->setContextProperty("config", &configModel);
	importView.rootContext()->setContextProperty("i18n", &i18nModel);
	importView.rootContext()->setContextProperty("portMenu", &api);
	importView.rootContext()->setContextProperty("importer", &importModel);
	importView.setSource(QUrl("qrc:/qml/symbian/ImportWindow.qml"));
	reportErrors("ImportWindow.qml", importView.errors());
	if (!importView.rootObject()) fail("ImportWindow.qml: no root object");
	importView.setSource(QUrl());
}

int main(int argc, char** argv) {
	qInstallMsgHandler(messageHandler);
	QApplication app(argc, argv);
	staticChecks();
	runtimeChecks();
	if (g_warnings > 0) fail(QString("%1 QML/Qt warning(s)").arg(g_warnings));
	printf("%d failures\n", g_failures);
	return g_failures ? 1 : 0;
}
