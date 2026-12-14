#include "ConfigModel.h"
#include "../overlay/Config.h" // relative: the Symbian build finds ka3d's config.h first
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace redbound {

namespace {

bool parseDouble(const std::string& text, double& out) {
	const char* s = text.c_str();
	while (*s && std::isspace((unsigned char)*s)) ++s;
	if (!*s) return false;
	char* end = 0;
	const double v = std::strtod(s, &end);
	if (end == s) return false;
	while (*end && std::isspace((unsigned char)*end)) ++end;
	if (*end != '\0') return false;
	if (v != v || v > 1e300 || v < -1e300) return false;
	out = v;
	return true;
}

QString formatNumber(double v) {
	char buf[64];
	snprintf(buf, sizeof(buf), "%g", v);
	return QString::fromLatin1(buf);
}

bool inChoices(const char* choices, const std::string& value) {
	if (!choices) return false;
	const std::string all = choices;
	size_t start = 0;
	for (;;) {
		const size_t bar = all.find('|', start);
		const std::string item = all.substr(start, bar == std::string::npos ? std::string::npos : bar - start);
		if (item == value) return true;
		if (bar == std::string::npos) break;
		start = bar + 1;
	}
	return false;
}

}

ConfigModel::ConfigModel(Config& config, QObject* parent) : QObject(parent), m_config(config), m_rev(0) {
	clearChanges();
}

const SettingKey* ConfigModel::lookup(const QString& key) const {
	const std::string k = key.toUtf8().constData();
	const SettingKey* setting = findSettingKey(k);
	if (!setting && m_unknownLogged.insert(k).second) printf("Menu: unknown setting %s\n", k.c_str());
	return setting;
}

double ConfigModel::numberValue(const SettingKey& key) const {
	double v = 0;
	if (!parseDouble(m_config.str(key.key, ""), v)) {
		v = 0;
		parseDouble(key.def, v);
	}
	if (v < key.min) v = key.min;
	if (v > key.max) v = key.max;
	return v;
}

QString ConfigModel::effectiveValue(const SettingKey& key) const {
	const std::string raw = m_config.str(key.key, "");
	switch (key.kind) {
	case SettingKey::Flag:
		if (raw == "0" || raw == "1") return QString::fromLatin1(raw.c_str());
		return QString::fromLatin1(key.def);
	case SettingKey::Number:
		return formatNumber(numberValue(key));
	case SettingKey::Choice:
		if (inChoices(key.choices, raw)) return QString::fromUtf8(raw.c_str());
		return QString::fromLatin1(key.def);
	}
	return QString();
}

QString ConfigModel::value(const QString& key) const {
	const SettingKey* setting = lookup(key);
	return setting ? effectiveValue(*setting) : QString();
}

bool ConfigModel::flag(const QString& key) const {
	const SettingKey* setting = lookup(key);
	if (!setting || setting->kind != SettingKey::Flag) return false;
	return effectiveValue(*setting) == QLatin1String("1");
}

double ConfigModel::num(const QString& key) const {
	const SettingKey* setting = lookup(key);
	if (!setting) return 0;
	if (setting->kind == SettingKey::Number) return numberValue(*setting);
	double v = 0;
	if (!parseDouble(effectiveValue(*setting).toUtf8().constData(), v)) return 0;
	return v;
}

double ConfigModel::minimum(const QString& key) const {
	const SettingKey* setting = lookup(key);
	return setting && setting->kind == SettingKey::Number ? setting->min : 0;
}

double ConfigModel::maximum(const QString& key) const {
	const SettingKey* setting = lookup(key);
	return setting && setting->kind == SettingKey::Number ? setting->max : 0;
}

double ConfigModel::step(const QString& key) const {
	const SettingKey* setting = lookup(key);
	return setting && setting->kind == SettingKey::Number ? setting->step : 0;
}

QStringList ConfigModel::choices(const QString& key) const {
	const SettingKey* setting = lookup(key);
	if (!setting || setting->kind != SettingKey::Choice || !setting->choices) return QStringList();
	return QString::fromLatin1(setting->choices).split(QChar('|'));
}

void ConfigModel::setValue(const QString& key, const QString& v) {
	const SettingKey* setting = lookup(key);
	if (!setting || setting->kind != SettingKey::Choice) return;
	const std::string value = v.toUtf8().constData();
	if (!inChoices(setting->choices, value)) return;
	const QString before = effectiveValue(*setting);
	m_config.set(setting->key, value);
	if (before != effectiveValue(*setting)) bumpChanged();
}

void ConfigModel::setFlag(const QString& key, bool on) {
	const SettingKey* setting = lookup(key);
	if (!setting || setting->kind != SettingKey::Flag) return;
	const char* value = on ? "1" : "0";
	const QString before = effectiveValue(*setting);
	m_config.set(setting->key, value);
	if (before != effectiveValue(*setting)) bumpChanged();
}

void ConfigModel::setNum(const QString& key, double v) {
	const SettingKey* setting = lookup(key);
	if (!setting || setting->kind != SettingKey::Number) return;
	if (v != v) return;
	double x = v;
	if (x < setting->min) x = setting->min;
	if (x > setting->max) x = setting->max;
	double rounded = setting->min + std::floor((x - setting->min) / setting->step + 0.5) * setting->step;
	if (rounded < setting->min) rounded = setting->min;
	if (rounded > setting->max) rounded = setting->max;
	const float stored = (float)rounded;
	const QString before = effectiveValue(*setting);
	m_config.setNum(setting->key, stored);
	if (before != effectiveValue(*setting)) bumpChanged();
}

int ConfigModel::rev() const {
	return m_rev;
}

void ConfigModel::bumpChanged() {
	++m_rev;
	emit changed();
}

std::vector<std::string> ConfigModel::changedKeys() const {
	std::vector<std::string> keys;
	int count = 0;
	const SettingKey* all = settingKeys(count);
	for (int i = 0; i < count; ++i) {
		const std::map<std::string, QString>::const_iterator it = m_baseline.find(all[i].key);
		if (it == m_baseline.end() || it->second != effectiveValue(all[i])) keys.push_back(all[i].key);
	}
	std::sort(keys.begin(), keys.end());
	return keys;
}

void ConfigModel::clearChanges() {
	m_baseline.clear();
	int count = 0;
	const SettingKey* all = settingKeys(count);
	for (int i = 0; i < count; ++i) m_baseline[all[i].key] = effectiveValue(all[i]);
}

}
