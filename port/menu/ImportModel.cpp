#include "ImportModel.h"
#include "I18nModel.h"
#include "../platform/ImportWorker.h" // relative, as with Config.h
#include "../launcher/Paths.h"         // not "Paths.h": the Symbian SDK has stdapis/paths.h
#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtGui/QFileDialog>
#include <cstdio>
#include <string>
#include <vector>

namespace redbound {

namespace {

QString fromPath(const std::string& p) { return QFile::decodeName(p.c_str()); }
std::string toPath(const QString& p) { return std::string(QFile::encodeName(p).constData()); }

}

ImportModel::ImportModel(I18nModel& i18n, bool firstRun, QObject* parent)
	: QObject(parent), m_i18n(i18n), m_firstRun(firstRun), m_busy(false), m_files(0), m_percent(0),
	  m_waitingUnknown(false), m_worker(0), m_imported(false), m_finishedSent(false) {
	search();
}

ImportModel::~ImportModel() {
	stopWorker();
	if (m_waitingUnknown) discardDebImport(defaultGameDir());
}

void ImportModel::search() {
	if (m_worker || m_waitingUnknown) return;
	m_candidates.clear();
	const std::vector<std::string> found = findDebCandidates();
	printf("Import: %d candidate(s) found\n", (int)found.size());
	for (size_t i = 0; i < found.size(); ++i) {
		const QString path = fromPath(found[i]);
		m_candidates.append(path);
		printf("Import: candidate %s\n", found[i].c_str());
	}
	emit candidatesChanged();
}

void ImportModel::start(const QString& debPath) {
	if (m_worker || m_waitingUnknown) return;
	const QString path = QDir::fromNativeSeparators(debPath);
	if (path.isEmpty()) return;
	const std::string deb = toPath(path);
	const std::string dest = defaultGameDir();
	printf("Import: %s into %s\n", deb.c_str(), dest.c_str());
	m_error.clear();
	m_files = 0;
	m_percent = 0;
	m_imported = false;
	m_worker = new ImportWorker(deb, dest, this);
	connect(m_worker, SIGNAL(progress(int, int)), this, SLOT(onProgress(int, int)), Qt::QueuedConnection);
	connect(m_worker, SIGNAL(done(bool, QString, bool)), this, SLOT(onDone(bool, QString, bool)), Qt::QueuedConnection);
	m_busy = true;
	emit stateChanged();
	m_worker->start();
}

void ImportModel::chooseFile() {
	if (m_worker || m_waitingUnknown) return;
	const QString path = QFileDialog::getOpenFileName(0, m_i18n.t("import.choose"), "F:/", "*.deb");
	if (path.isEmpty()) return;
	start(QDir::fromNativeSeparators(path));
}

void ImportModel::onProgress(int files, int percent) {
	if (!m_worker) return;
	m_files = files;
	m_percent = percent;
	emit stateChanged();
}

void ImportModel::onDone(bool ok, QString error, bool knownVersion) {
	if (!m_worker) return; // cancelled: leave() already waited and finished
	m_worker->wait();
	const DebImportResult r = m_worker->result();
	delete m_worker;
	m_worker = 0;
	m_busy = false;
	if (!ok) {
		printf("Import: failed: %s\n", r.error.c_str());
		m_error = m_i18n.t("import.failed");
		m_error.replace(QString::fromLatin1("{error}"), error);
		emit stateChanged();
		return;
	}
	printf("Import: done, %d files (%.1f MB), SHA-256 %s%s\n", r.files, r.bytes / 1048576.0, r.sha256.c_str(),
		knownVersion ? "" : " (unknown version)");
	if (!knownVersion) {
		m_sha = QString::fromLatin1(r.sha256.c_str());
		m_waitingUnknown = true;
		emit stateChanged();
		emit unknownVersion();
		return;
	}
	emit stateChanged();
	finish(true);
}

void ImportModel::declineUnknown() {
	m_waitingUnknown = false;
	m_sha.clear();
	// The new files are still in <dest>.partial; the data in place stays.
	discardDebImport(defaultGameDir());
	printf("Import: unknown version declined, the data in place is kept\n");
	m_error.clear();
	emit stateChanged();
}

void ImportModel::keepUnknown(bool keep) {
	if (!m_waitingUnknown) return;
	if (!keep) {
		declineUnknown();
		return;
	}
	m_waitingUnknown = false;
	m_sha.clear();
	std::string error;
	if (!commitDebImport(defaultGameDir(), error)) {
		printf("Import: failed: %s\n", error.c_str());
		m_error = m_i18n.t("import.failed");
		m_error.replace(QString::fromLatin1("{error}"), QString::fromUtf8(error.c_str()));
		emit stateChanged();
		return;
	}
	printf("Import: unknown version kept\n");
	emit stateChanged();
	finish(true);
}

void ImportModel::leave() {
	stopWorker();
	const bool wasBusy = m_busy;
	m_busy = false;
	if (m_waitingUnknown)
		declineUnknown(); // leaving without keeping the unknown version removes the data
	else if (wasBusy) {
		m_sha.clear();
		emit stateChanged();
	}
	finish(false);
}

void ImportModel::stopWorker() {
	if (!m_worker) return;
	printf("Import: cancelling\n");
	m_worker->cancel();
	m_worker->wait();
	// Finished before the cancel with an unknown version: nobody will answer for it.
	const DebImportResult& r = m_worker->result();
	if (r.ok && !r.knownVersion) discardDebImport(defaultGameDir());
	delete m_worker; // a done() still queued for it is ignored by onDone (m_worker is 0)
	m_worker = 0;
}

void ImportModel::finish(bool imported) {
	if (m_finishedSent) return;
	m_finishedSent = true;
	m_imported = imported;
	emit finished(imported);
}

}
