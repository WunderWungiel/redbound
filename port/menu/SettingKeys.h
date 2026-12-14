#pragma once
#include <string>

namespace redbound {

struct SettingKey {
	enum Kind { Flag, Number, Choice };
	const char* key;
	Kind kind;
	const char* def;      // as stored in config.ini
	float min, max, step; // Number only
	const char* choices;  // Choice only: "|"-separated
};

// The one table of settings, defaults and ranges (general.language belongs to
// I18nModel). Returns 0 for an unknown key.
const SettingKey* findSettingKey(const std::string& key);
const SettingKey* settingKeys(int& count);

}
