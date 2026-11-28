#include "ImportPage.h"
#include "../launcher/Paths.h" // not "Paths.h": the Symbian SDK has stdapis/paths.h
#include "../overlay/I18n.h"
#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QFileInfo>
#include <QtGui/QCloseEvent>
#include <QtGui/QFileDialog>
#include <QtGui/QHBoxLayout>
#include <QtGui/QLabel>
#include <QtGui/QListWidget>
#include <QtGui/QMessageBox>
#include <QtGui/QProgressBar>
#include <QtGui/QPushButton>
#include <QtGui/QVBoxLayout>
#include <cstdio>
#include <vector>

namespace redbound {

namespace {

const int kRowHeight = 56; // touch-sized, at least 48 px

QString text(const char* key) { return QString::fromUtf8(tr(key)); }

QString fromPath(const std::string& p) { return QFile::decodeName(p.c_str()); }
std::string toPath(const QString& p) { return std::string(QFile::encodeName(p).constData()); }

QPushButton* makeButton(const char* key, QWidget* parent) {
	QPushButton* b = new QPushButton(text(key), parent);
	b->setMinimumHeight(kRowHeight);
	return b;
}

}

// --- ImportWorker ---

ImportWorker::ImportWorker(const std::string& debPath, const std::string& destDir, QObject* parent)
	: QThread(parent), m_deb(debPath), m_dest(destDir), m_cancel(0), m_files(0), m_percent(0) {}

void ImportWorker::run() {
	m_result = importDeb(m_deb, m_dest, this);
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

// --- ImportPage ---

ImportPage::ImportPage(QWidget* parent)
	: QWidget(parent), m_worker(0), m_imported(false), m_finishedSent(false) {
#ifdef Q_OS_SYMBIAN
	setAttribute(Qt::WA_LockLandscapeOrientation);
#endif
	QVBoxLayout* layout = new QVBoxLayout(this);

	QLabel* title = new QLabel(text("import.title"), this);
	QFont titleFont = title->font();
	titleFont.setBold(true);
	titleFont.setPointSize(titleFont.pointSize() * 3 / 2);
	title->setFont(titleFont);
	layout->addWidget(title);

	QLabel* explain = new QLabel(text("import.explain"), this);
	explain->setWordWrap(true);
	layout->addWidget(explain);

	QLabel* found = new QLabel(text("import.found"), this);
	layout->addWidget(found);

	m_list = new QListWidget(this);
	layout->addWidget(m_list, 1);

	m_bar = new QProgressBar(this);
	m_bar->setRange(0, 100);
	m_bar->setValue(0);
	m_bar->hide();
	layout->addWidget(m_bar);

	m_status = new QLabel(this);
	m_status->setWordWrap(true);
	layout->addWidget(m_status);

	QHBoxLayout* buttons = new QHBoxLayout;
	m_import = makeButton("import.start", this);
	m_choose = makeButton("import.choose", this);
	m_search = makeButton("import.search", this);
	m_quit = makeButton("import.quit", this);
	buttons->addWidget(m_import);
	buttons->addWidget(m_choose);
	buttons->addWidget(m_search);
	buttons->addWidget(m_quit);
	layout->addLayout(buttons);

	connect(m_import, SIGNAL(clicked()), this, SLOT(startSelected()));
	connect(m_choose, SIGNAL(clicked()), this, SLOT(chooseFile()));
	connect(m_search, SIGNAL(clicked()), this, SLOT(search()));
	connect(m_quit, SIGNAL(clicked()), this, SLOT(quit()));
	connect(m_list, SIGNAL(itemSelectionChanged()), this, SLOT(selectionChanged()));

	search();
}

ImportPage::~ImportPage() { stopWorker(); }

void ImportPage::search() {
	m_list->clear();
	const std::vector<std::string> found = findDebCandidates();
	printf("Import: %d candidate(s) found\n", (int)found.size());
	for (size_t i = 0; i < found.size(); ++i) {
		const QString path = fromPath(found[i]);
		QListWidgetItem* item = new QListWidgetItem(QDir::toNativeSeparators(path), m_list);
		item->setData(Qt::UserRole, path);
		item->setSizeHint(QSize(0, kRowHeight));
		printf("Import: candidate %s\n", found[i].c_str());
	}
	if (found.empty()) {
		QListWidgetItem* item = new QListWidgetItem(text("import.none"), m_list);
		item->setFlags(Qt::NoItemFlags);
		item->setSizeHint(QSize(0, kRowHeight));
	} else {
		m_list->setCurrentRow(0);
	}
	selectionChanged();
}

void ImportPage::selectionChanged() {
	QListWidgetItem* item = m_list->currentItem();
	m_import->setEnabled(!m_worker && item && !item->data(Qt::UserRole).toString().isEmpty());
}

void ImportPage::startSelected() {
	QListWidgetItem* item = m_list->currentItem();
	if (!item) return;
	const QString path = item->data(Qt::UserRole).toString();
	if (!path.isEmpty()) start(path);
}

void ImportPage::chooseFile() {
	const std::vector<std::string> dirs = debSearchDirs();
	QString startDir;
	for (size_t i = 0; i < dirs.size() && startDir.isEmpty(); ++i)
		if (QFileInfo(fromPath(dirs[i])).isDir()) startDir = fromPath(dirs[i]);
	const QString path = QFileDialog::getOpenFileName(this, text("import.choose"), startDir, "*.deb");
	if (path.isEmpty()) return;
	start(QDir::fromNativeSeparators(path));
}

void ImportPage::start(const QString& debPath) {
	if (m_worker) return;
	const std::string deb = toPath(debPath);
	const std::string dest = defaultGameDir();
	printf("Import: %s into %s\n", deb.c_str(), dest.c_str());
	m_worker = new ImportWorker(deb, dest, this);
	connect(m_worker, SIGNAL(progress(int, int)), this, SLOT(onProgress(int, int)), Qt::QueuedConnection);
	connect(m_worker, SIGNAL(done(bool, QString, bool)), this, SLOT(onDone(bool, QString, bool)), Qt::QueuedConnection);
	m_bar->setValue(0);
	m_bar->show();
	m_status->setText(text("import.progress").replace("{n}", "0"));
	setBusy(true);
	m_worker->start();
}

void ImportPage::setBusy(bool busy) {
	m_list->setEnabled(!busy);
	m_choose->setEnabled(!busy);
	m_search->setEnabled(!busy);
	selectionChanged();
}

void ImportPage::onProgress(int files, int percent) {
	if (!m_worker) return;
	m_bar->setValue(percent);
	m_status->setText(text("import.progress").replace("{n}", QString::number(files)));
}

void ImportPage::onDone(bool ok, QString error, bool knownVersion) {
	if (!m_worker) return; // cancelled: quit() already waited and finished
	m_worker->wait();
	const DebImportResult r = m_worker->result();
	delete m_worker;
	m_worker = 0;
	m_bar->hide();
	setBusy(false);
	if (!ok) {
		printf("Import: failed: %s\n", r.error.c_str());
		m_status->setText(text("import.failed").replace("{error}", error));
		return;
	}
	printf("Import: done, %d files (%.1f MB), SHA-256 %s%s\n", r.files, r.bytes / 1048576.0, r.sha256.c_str(),
		knownVersion ? "" : " (unknown version)");
	if (!knownVersion) {
		const QString question = text("import.unknown_version").replace("{sha}", QString::fromLatin1(r.sha256.c_str()));
		const QMessageBox::StandardButton answer = QMessageBox::question(this, text("import.title"), question,
			QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
		if (answer != QMessageBox::Yes) {
			// importDeb already put the data in place; take it away again.
			const std::string data = defaultGameDir() + "/data";
			const bool removed = removeDirectoryTree(data);
			printf("Import: unknown version declined, %s %s\n", removed ? "removed" : "could not remove", data.c_str());
			m_status->clear();
			return;
		}
	}
	finish(true);
}

void ImportPage::stopWorker() {
	if (!m_worker) return;
	printf("Import: cancelling\n");
	m_worker->cancel();
	m_worker->wait();
	delete m_worker; // a done() still queued for it is ignored by onDone (m_worker is 0)
	m_worker = 0;
}

void ImportPage::quit() {
	stopWorker();
	finish(false);
}

void ImportPage::finish(bool imported) {
	if (m_finishedSent) return;
	m_finishedSent = true;
	m_imported = imported;
	emit finished(imported);
}

void ImportPage::closeEvent(QCloseEvent* e) {
	e->ignore();
	quit();
}

}
