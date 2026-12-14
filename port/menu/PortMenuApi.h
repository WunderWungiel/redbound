#pragma once
#include <QtCore/QObject>
#include <QtCore/QString>
#include <QtCore/QVariantList>
#include <string>
#include <vector>

namespace redbound {

struct PortMenuResult {
	PortMenuResult() : quit(false), reimport(false), recalibrate(false) {}
	bool quit;         // quitGame() or a quit request from Symbian
	bool reimport;     // reimport(): end the session and show the import screen
	bool recalibrate;  // recalibrate() was pressed
	std::vector<std::string> changedKeys; // ConfigModel::changedKeys() at close, plus "general.language" if it changed
};

// The `portMenu` context property of the menu QML: the actions it can ask for
// and the read-only facts about the app it shows. No GL and no view.
class PortMenuApi : public QObject {
	Q_OBJECT
	Q_PROPERTY(QString version READ version CONSTANT)
	Q_PROPERTY(QString dataDir READ dataDir CONSTANT)
	Q_PROPERTY(bool dataOk READ dataOk CONSTANT)
	Q_PROPERTY(int recordsRev READ recordsRev NOTIFY recordsChanged)
public:
	explicit PortMenuApi(QObject* parent = 0);
	QString version() const;
	QString dataDir() const;
	bool dataOk() const;
	int recordsRev() const { return m_recordsRev; }

	Q_INVOKABLE void close();
	Q_INVOKABLE void quitGame();
	Q_INVOKABLE void reimport();
	Q_INVOKABLE void recalibrate();
	Q_INVOKABLE QVariantList records() const;   // level 2 records in metres, best first
	Q_INVOKABLE bool recordsAreDefault() const;
	Q_INVOKABLE void clearRecords();            // clearArcadeRecords(), log "Menu: records cleared", recordsChanged()
	Q_INVOKABLE void openUrl(const QString& url); // QDesktopServices::openUrl, log the URL

	const PortMenuResult& result() const { return m_result; }
	void reset();                               // a fresh result before each exec

signals:
	void closeRequested();                      // close/quitGame/reimport: the host leaves its loop
	void recordsChanged();

private:
	friend class PortMenuHost;
	PortMenuResult m_result;
	int m_recordsRev;
};

}
