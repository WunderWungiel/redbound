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

class Config;

// A setting as the game uses it and the menu shows it: the stored value if it
// is valid, a number clamped to its range, anything else invalid or missing
// as the table's default. Numbers come back formatted with %g. An unknown key
// reads as "", false or 0.
std::string settingValue(const Config& config, const std::string& key);
std::string settingValue(const Config& config, const SettingKey& key);
float settingNum(const Config& config, const std::string& key);
bool settingFlag(const Config& config, const std::string& key);
// True if text is a number with nothing else around it but spaces.
bool parseSettingNumber(const std::string& text, double& out);
bool isSettingChoice(const SettingKey& key, const std::string& value);

}
