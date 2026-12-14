#include "SettingKeys.h"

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

}
