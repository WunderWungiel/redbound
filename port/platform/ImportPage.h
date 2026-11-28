#pragma once
#include "../launcher/DebImport.h" // relative, as with Paths.h
#include <QtCore/QAtomicInt>
#include <QtCore/QString>
#include <QtCore/QThread>
#include <QtGui/QWidget>
#include <string>

class QLabel;
class QListWidget;
class QProgressBar;
class QPushButton;

namespace redbound {

// Runs importDeb on its own thread. Never touches a widget: everything it
// reports goes out through signals, which the page connects as queued.
class ImportWorker : public QThread, public DebImportProgress {
	Q_OBJECT
public:
	ImportWorker(const std::string& debPath, const std::string& destDir, QObject* parent = 0);
	void cancel() { m_cancel = 1; }
	// Valid once done() was emitted (or the thread finished).
	const DebImportResult& result() const { return m_result; }

	void onFile(const std::string& relativePath, int filesSoFar);
	void onBytes(long long done, long long total);
	bool cancelled() { return m_cancel != 0; }

signals:
	void progress(int files, int percent);
	void done(bool ok, QString error, bool knownVersion);

protected:
	void run();

private:
	std::string m_deb;
	std::string m_dest;
	QAtomicInt m_cancel;
	DebImportResult m_result;
	int m_files;
	int m_percent;
};

// The screen shown before the game when there is no imported data: lists the
// .deb files found on the phone, offers a file dialog, imports with progress.
class ImportPage : public QWidget {
	Q_OBJECT
public:
	ImportPage(QWidget* parent = 0);
	~ImportPage();
	// What finished() last reported.
	bool imported() const { return m_imported; }

signals:
	void finished(bool imported);

protected:
	void closeEvent(QCloseEvent* e);

private slots:
	void search();
	void startSelected();
	void chooseFile();
	void quit();
	void selectionChanged();
	void onProgress(int files, int percent);
	void onDone(bool ok, QString error, bool knownVersion);

private:
	QListWidget* m_list;
	QPushButton* m_import;
	QPushButton* m_choose;
	QPushButton* m_search;
	QPushButton* m_quit;
	QProgressBar* m_bar;
	QLabel* m_status;
	ImportWorker* m_worker;
	bool m_imported;
	bool m_finishedSent;
	void start(const QString& debPath);
	void setBusy(bool busy);
	void finish(bool imported);
	void stopWorker();
};

}
