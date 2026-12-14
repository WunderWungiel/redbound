#include "Config.h"
#include "../menu/SettingKeys.h"
#include "../launcher/Paths.h" // not "Paths.h": the Symbian SDK has stdapis/paths.h
#include <cstdio>
#include <cstdlib>
#include <sys/stat.h>

namespace redbound {

Config& Config::get() { static Config c; return c; }

std::string Config::path() const { return userConfigDir() + "/config.ini"; }

void Config::load() {
	FILE* f = fopen(path().c_str(), "r");
	if (!f) return;
	char line[512];
	while (fgets(line, sizeof(line), f)) {
		std::string s = line;
		while (!s.empty() && (s[s.size() - 1] == '\n' || s[s.size() - 1] == '\r')) s.erase(s.size() - 1);
		const size_t eq = s.find('=');
		if (eq == std::string::npos || s[0] == '#') continue;
		m_v[s.substr(0, eq)] = s.substr(eq + 1);
	}
	fclose(f);
	migrate();
}

void Config::migrate() {
	bool changed = false;
	const std::map<std::string, std::string>::iterator accelerometer = m_v.find("controls.accelerometer");
	if (accelerometer != m_v.end()) {
		if (accelerometer->second == "1") m_v["controls.touch"] = "accelerometer";
		m_v.erase(accelerometer);
		changed = true;
	}
	const std::map<std::string, std::string>::iterator touch = m_v.find("controls.touch");
	if (touch != m_v.end() && touch->second != "modern" && touch->second != "classic" && touch->second != "accelerometer") {
		m_v.erase(touch);
		changed = true;
	}
	static const char* const obsolete[] = { "controls.scheme", "controls.touch_swap_sides" };
	for (size_t i = 0; i < sizeof(obsolete) / sizeof(obsolete[0]); ++i) changed = m_v.erase(obsolete[i]) > 0 || changed;
	if (changed) save();
}

void Config::save() const {
	const std::string p = path();
	makeDirectories(p.substr(0, p.find_last_of('/')));
	FILE* f = fopen(p.c_str(), "w");
	if (!f) return;
	fprintf(f, "# Redbound settings\n");
	for (std::map<std::string, std::string>::const_iterator kv = m_v.begin(); kv != m_v.end(); ++kv) fprintf(f, "%s=%s\n", kv->first.c_str(), kv->second.c_str());
	fclose(f);
}

std::string Config::str(const std::string& k, const std::string& def) const { std::map<std::string, std::string>::const_iterator it = m_v.find(k); return it == m_v.end() ? def : it->second; }
bool Config::flag(const std::string& k, bool def) const { std::map<std::string, std::string>::const_iterator it = m_v.find(k); return it == m_v.end() ? def : it->second == "1"; }
float Config::num(const std::string& k, float def) const { std::map<std::string, std::string>::const_iterator it = m_v.find(k); return it == m_v.end() ? def : (float)atof(it->second.c_str()); }
void Config::setNum(const std::string& k, float v) { char b[32]; snprintf(b, sizeof(b), "%g", v); m_v[k] = b; }

void Config::applyToEnvironment() const {
	const char* map[][2] = {
		{ "improvements.visible_sections", "REDBOUND_ORIGINAL_SECTIONS" },
	};
	for (size_t i = 0; i < sizeof(map) / sizeof(map[0]); ++i) {
		setEnvironment(map[i][1], settingFlag(*this, map[i][0]) ? 0 : "1");
	}
}

}
