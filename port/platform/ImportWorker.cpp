#include "ImportWorker.h"
#include <QtCore/QString>

namespace redbound {

ImportWorker::ImportWorker(const std::string& debPath, const std::string& destDir, QObject* parent)
	: QThread(parent), m_deb(debPath), m_dest(destDir), m_cancel(0), m_files(0), m_percent(0) {}

void ImportWorker::run() {
	// An unknown version stays in <dest>.partial until the user answers
	// (ImportModel::keepUnknown), so the data in place is not lost by asking.
	m_result = extractDeb(m_deb, m_dest, this);
	if (m_result.ok && m_result.knownVersion && !commitDebImport(m_dest, m_result.error)) m_result.ok = false;
	emit done(m_result.ok, QString::fromUtf8(m_result.error.c_str()), m_result.knownVersion);
}

void ImportWorker::onFile(const std::string&, int filesSoFar) {
	m_files = filesSoFar;
	// Every file would flood the GUI thread's queue; the bar moves in onBytes.
	if (filesSoFar % 20 == 0) emit progress(m_files, m_percent);
}

void ImportWorker::onBytes(long long done, long long total) {
	const int percent = total > 0 ? (int)(done * 100 / total) : 0;
	if (percent == m_percent) return;
	m_percent = percent;
	emit progress(m_files, m_percent);
}

}
