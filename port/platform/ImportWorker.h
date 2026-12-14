#pragma once
#include "../launcher/DebImport.h" // relative, as with Paths.h
#include <QtCore/QAtomicInt>
#include <QtCore/QString>
#include <QtCore/QThread>
#include <string>

namespace redbound {

// Runs importDeb on its own thread. Never touches a widget: everything it
// reports goes out through signals, which the models connect as queued.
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

}
