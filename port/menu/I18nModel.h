#pragma once
#include <QtCore/QObject>
#include <QtCore/QString>
#include <QtCore/QVariantList>

namespace redbound {

class Config;

class I18nModel : public QObject {
	Q_OBJECT
	Q_PROPERTY(int rev READ rev NOTIFY revChanged)
	Q_PROPERTY(QString language READ language NOTIFY revChanged) // "auto" or a code, as stored
public:
	explicit I18nModel(Config& config, QObject* parent = 0);
	Q_INVOKABLE QString t(const QString& key) const; // UTF-8 text; "\n" already a line break
	Q_INVOKABLE QString tf(const QString& key, const QString& arg) const; // first %s or %d replaced by arg
	// [{code:"auto", name:t("game.language_auto")}, {code, name}, ...] in file order
	Q_INVOKABLE QVariantList languages() const;
	Q_INVOKABLE void setLanguage(const QString& code); // unknown code ignored; stores general.language, Strings::load, rev+1
	QString language() const;
	int rev() const;
signals:
	void revChanged();
private:
	Config& m_config;
	int m_rev;
};

}
