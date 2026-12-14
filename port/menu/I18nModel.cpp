#include "I18nModel.h"
#include "../overlay/I18n.h"
#include "../overlay/Config.h" // relative: the Symbian build finds ka3d's config.h first
#include <QtCore/QVariant>
#include <string>
#include <utility>
#include <vector>

namespace redbound {

I18nModel::I18nModel(Config& config, QObject* parent) : QObject(parent), m_config(config), m_rev(0) {
	Strings::get().load(m_config.str("general.language", "auto"));
}

QString I18nModel::t(const QString& key) const {
	const std::string utf8 = key.toUtf8().constData();
	return QString::fromUtf8(Strings::get().tr(utf8.c_str()));
}

QString I18nModel::tf(const QString& key, const QString& arg) const {
	QString text = t(key);
	const QString percentS = QString::fromLatin1("%s");
	const QString percentD = QString::fromLatin1("%d");
	const int ps = text.indexOf(percentS);
	const int pd = text.indexOf(percentD);
	int pos = -1;
	if (ps >= 0 && pd >= 0) pos = ps < pd ? ps : pd;
	else if (ps >= 0) pos = ps;
	else if (pd >= 0) pos = pd;
	if (pos >= 0) text.replace(pos, 2, arg);
	return text;
}

QVariantList I18nModel::languages() const {
	QVariantList list;
	QVariantMap autoEntry;
	autoEntry.insert("code", QString::fromLatin1("auto"));
	autoEntry.insert("name", t("game.language_auto"));
	list.append(autoEntry);
	const std::vector<std::pair<std::string, std::string> > available = Strings::get().available();
	for (size_t i = 0; i < available.size(); ++i) {
		QVariantMap entry;
		entry.insert("code", QString::fromUtf8(available[i].first.c_str()));
		entry.insert("name", QString::fromUtf8(available[i].second.c_str()));
		list.append(entry);
	}
	return list;
}

void I18nModel::setLanguage(const QString& code) {
	bool known = code == QLatin1String("auto");
	if (!known) {
		const std::vector<std::pair<std::string, std::string> > available = Strings::get().available();
		for (size_t i = 0; i < available.size() && !known; ++i) {
			known = code == QString::fromUtf8(available[i].first.c_str());
		}
	}
	if (!known) return;
	const std::string utf8 = code.toUtf8().constData();
	m_config.set("general.language", utf8);
	Strings::get().load(utf8);
	++m_rev;
	emit revChanged();
}

QString I18nModel::language() const {
	return QString::fromUtf8(m_config.str("general.language", "auto").c_str());
}

int I18nModel::rev() const {
	return m_rev;
}

}
