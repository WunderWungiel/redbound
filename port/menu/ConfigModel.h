#pragma once
#include "SettingKeys.h"
#include <QtCore/QObject>
#include <QtCore/QString>
#include <QtCore/QStringList>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace redbound {

class Config;

class ConfigModel : public QObject {
	Q_OBJECT
	Q_PROPERTY(int rev READ rev NOTIFY changed)
public:
	explicit ConfigModel(Config& config, QObject* parent = 0);
	Q_INVOKABLE QString value(const QString& key) const; // stored value if valid, else the default
	Q_INVOKABLE bool flag(const QString& key) const;
	Q_INVOKABLE double num(const QString& key) const;
	Q_INVOKABLE double minimum(const QString& key) const;
	Q_INVOKABLE double maximum(const QString& key) const;
	Q_INVOKABLE double step(const QString& key) const;
	Q_INVOKABLE QStringList choices(const QString& key) const;
	Q_INVOKABLE void setValue(const QString& key, const QString& v); // Choice keys; ignores a value not in choices
	Q_INVOKABLE void setFlag(const QString& key, bool on);
	Q_INVOKABLE void setNum(const QString& key, double v); // clamped, rounded to step
	int rev() const;
	// Keys whose value differs from when the model was made or last cleared.
	std::vector<std::string> changedKeys() const;
	void clearChanges();
signals:
	void changed();
private:
	const SettingKey* lookup(const QString& key) const;
	QString effectiveValue(const SettingKey& key) const;
	double numberValue(const SettingKey& key) const;
	void bumpChanged();
	Config& m_config;
	int m_rev;
	std::map<std::string, QString> m_baseline;
	mutable std::set<std::string> m_unknownLogged;
};

}
