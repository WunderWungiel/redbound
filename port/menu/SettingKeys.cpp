#include "SettingKeys.h"
#include "../overlay/Config.h" // relative: the Symbian build finds ka3d's config.h first
#include <cctype>
#include <cstdio>
#include <cstdlib>

namespace redbound {

static const SettingKey kKeys[] = {
	{ "audio.mute", SettingKey::Flag, "0", 0.f, 0.f, 0.f, 0 },
	{ "audio.music_mute", SettingKey::Flag, "0", 0.f, 0.f, 0.f, 0 },
	{ "audio.sounds_mute", SettingKey::Flag, "0", 0.f, 0.f, 0.f, 0 },
	{ "audio.volume", SettingKey::Number, "1", 0.f, 1.f, 0.05f, 0 },
	{ "audio.music_volume", SettingKey::Number, "1", 0.f, 1.f, 0.05f, 0 },
	{ "audio.sounds_volume", SettingKey::Number, "1", 0.f, 1.f, 0.05f, 0 },
	{ "controls.touch", SettingKey::Choice, "modern", 0.f, 0.f, 0.f, "modern|classic|accelerometer" },
	{ "controls.camera_sensitivity", SettingKey::Number, "1", 0.3f, 3.f, 0.1f, 0 },
	{ "controls.invert_y", SettingKey::Flag, "0", 0.f, 0.f, 0.f, 0 },
	{ "controls.tilt_sensitivity", SettingKey::Number, "1", 0.4f, 2.5f, 0.1f, 0 },
	{ "controls.tilt_invert_x", SettingKey::Flag, "0", 0.f, 0.f, 0.f, 0 },
	{ "controls.tilt_invert_y", SettingKey::Flag, "0", 0.f, 0.f, 0.f, 0 },
	{ "controls.tilt_camera", SettingKey::Choice, "follow", 0.f, 0.f, 0.f, "follow|fixed" },
	{ "controls.vibration", SettingKey::Flag, "1", 0.f, 0.f, 0.f, 0 },
	{ "graphics.texture_format", SettingKey::Choice, "16bit", 0.f, 0.f, 0.f, "16bit|32bit" },
	{ "graphics.texture_scale", SettingKey::Choice, "1", 0.f, 0.f, 0.f, "1|2" },
	{ "graphics.water_reflection", SettingKey::Flag, "0", 0.f, 0.f, 0.f, 0 },
	{ "graphics.render_scale", SettingKey::Number, "1", 0.5f, 1.f, 0.05f, 0 },
	{ "graphics.fps_limit", SettingKey::Choice, "30", 0.f, 0.f, 0.f, "0|30|60" },
	{ "graphics.show_fps", SettingKey::Flag, "0", 0.f, 0.f, 0.f, 0 },
	{ "improvements.visible_sections", SettingKey::Flag, "1", 0.f, 0.f, 0.f, 0 },
};

const SettingKey* settingKeys(int& count) {
	count = (int)(sizeof(kKeys) / sizeof(kKeys[0]));
	return kKeys;
}

const SettingKey* findSettingKey(const std::string& key) {
	int count = 0;
	const SettingKey* keys = settingKeys(count);
	for (int i = 0; i < count; ++i) {
		if (key == keys[i].key) return &keys[i];
	}
	return 0;
}

bool parseSettingNumber(const std::string& text, double& out) {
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

bool isSettingChoice(const SettingKey& key, const std::string& value) {
	if (!key.choices) return false;
	const std::string all = key.choices;
	size_t start = 0;
	for (;;) {
		const size_t bar = all.find('|', start);
		if (all.substr(start, bar == std::string::npos ? std::string::npos : bar - start) == value) return true;
		if (bar == std::string::npos) return false;
		start = bar + 1;
	}
}

std::string settingValue(const Config& config, const SettingKey& key) {
	const std::string raw = config.str(key.key, "");
	switch (key.kind) {
	case SettingKey::Flag:
		return raw == "0" || raw == "1" ? raw : std::string(key.def);
	case SettingKey::Number: {
		double v = 0;
		if (!parseSettingNumber(raw, v) && !parseSettingNumber(key.def, v)) v = 0;
		if (v < key.min) v = key.min;
		if (v > key.max) v = key.max;
		char buf[32];
		snprintf(buf, sizeof(buf), "%g", v);
		return buf;
	}
	case SettingKey::Choice:
		return isSettingChoice(key, raw) ? raw : std::string(key.def);
	}
	return std::string();
}

std::string settingValue(const Config& config, const std::string& key) {
	const SettingKey* setting = findSettingKey(key);
	return setting ? settingValue(config, *setting) : std::string();
}

float settingNum(const Config& config, const std::string& key) {
	double v = 0;
	return parseSettingNumber(settingValue(config, key), v) ? (float)v : 0.f;
}

bool settingFlag(const Config& config, const std::string& key) {
	const SettingKey* setting = findSettingKey(key);
	return setting && setting->kind == SettingKey::Flag && settingValue(config, *setting) == "1";
}

}
