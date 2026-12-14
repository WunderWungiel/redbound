#include "PortMenuApi.h"
#include "../launcher/DebImport.h"
#include "../launcher/Records.h"
#include <QtCore/QUrl>
#include <QtGui/QDesktopServices>
#include <cstdio>
#include <vector>

#ifndef REDBOUND_VERSION
#define REDBOUND_VERSION "1.2.0"
#endif

namespace redbound {

PortMenuApi::PortMenuApi(QObject* parent) : QObject(parent), m_recordsRev(0) {}

QString PortMenuApi::version() const {
	return QString::fromLatin1(REDBOUND_VERSION);
}

QString PortMenuApi::dataDir() const {
	return QString::fromUtf8(defaultGameDir().c_str());
}

bool PortMenuApi::dataOk() const {
	return gameDataPresent(defaultGameDir());
}

void PortMenuApi::close() {
	emit closeRequested();
}

void PortMenuApi::quitGame() {
	m_result.quit = true;
	emit closeRequested();
}

void PortMenuApi::reimport() {
	m_result.reimport = true;
	emit closeRequested();
}

void PortMenuApi::recalibrate() {
	m_result.recalibrate = true;
}

QVariantList PortMenuApi::records() const {
	QVariantList list;
	const std::vector<int> scores = arcadeRecords();
	for (size_t i = 0; i < scores.size(); ++i) list.append(scores[i]);
	return list;
}

bool PortMenuApi::recordsAreDefault() const {
	return arcadeRecordsAreDefault();
}

void PortMenuApi::clearRecords() {
	clearArcadeRecords();
	printf("Menu: records cleared\n");
	++m_recordsRev;
	emit recordsChanged();
}

void PortMenuApi::openUrl(const QString& url) {
	printf("Menu: open url %s\n", url.toUtf8().constData());
	QDesktopServices::openUrl(QUrl(url));
}

void PortMenuApi::reset() {
	m_result = PortMenuResult();
}

}
