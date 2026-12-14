#pragma once
#include <QtCore/QObject>
#include <QtCore/QString>
#include <QtCore/QStringList>

namespace redbound {

class I18nModel;
class ImportWorker;

// The `importer` context property of ImportWindow.qml: lists the .deb files
// found on the phone, runs one import on a worker thread and reports its
// progress and result. No widgets and no GL.
class ImportModel : public QObject {
	Q_OBJECT
	Q_PROPERTY(QStringList candidates READ candidates NOTIFY candidatesChanged)
	Q_PROPERTY(bool busy READ busy NOTIFY stateChanged)
	Q_PROPERTY(int files READ files NOTIFY stateChanged)
	Q_PROPERTY(int percent READ percent NOTIFY stateChanged)
	Q_PROPERTY(QString error READ error NOTIFY stateChanged) // empty, or the last failure's text
	Q_PROPERTY(QString sha READ sha NOTIFY stateChanged)     // SHA-256 while waiting for keepUnknown()
	Q_PROPERTY(bool firstRun READ firstRun CONSTANT)         // no data yet: "Quit" instead of "Back"
public:
	explicit ImportModel(I18nModel& i18n, bool firstRun, QObject* parent = 0);
	~ImportModel();

	QStringList candidates() const { return m_candidates; }
	bool busy() const { return m_busy; }
	int files() const { return m_files; }
	int percent() const { return m_percent; }
	QString error() const { return m_error; }
	QString sha() const { return m_sha; }
	bool firstRun() const { return m_firstRun; }
	// What finished() last reported.
	bool imported() const { return m_imported; }

	Q_INVOKABLE void search();
	Q_INVOKABLE void start(const QString& debPath);
	Q_INVOKABLE void chooseFile();          // QFileDialog::getOpenFileName(), then start()
	Q_INVOKABLE void keepUnknown(bool keep); // the answer to unknownVersion()
	Q_INVOKABLE void leave();               // Quit/Back: cancels a running import, waits for the thread, finished(false)

signals:
	void candidatesChanged();
	void stateChanged();
	void unknownVersion();              // asks the QML for a QueryDialog (import.unknown_version)
	void finished(bool imported);

private slots:
	void onProgress(int files, int percent);
	void onDone(bool ok, QString error, bool knownVersion);

private:
	I18nModel& m_i18n;
	QStringList m_candidates;
	bool m_firstRun;
	bool m_busy;
	int m_files;
	int m_percent;
	QString m_error;
	QString m_sha;
	bool m_waitingUnknown;
	ImportWorker* m_worker;
	bool m_imported;
	bool m_finishedSent;

	void stopWorker();
	void declineUnknown();
	void finish(bool imported);
};

}
