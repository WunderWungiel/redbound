// ConfigModel over a private Config: defaults and ranges come from the
// SettingKeys table, hand-edited invalid values read as clamped or default,
// and changedKeys() tracks what differs from the snapshot.
#include "ConfigModel.h"
#include "Config.h"
#include "SettingKeys.h"
#include <QtCore/QObject>
#include <QtCore/QString>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

using namespace redbound;

static int failures = 0;

class SignalCounter : public QObject {
	Q_OBJECT
public:
	SignalCounter() : count(0) {}
	int count;
public slots:
	void bump() { ++count; }
};

static void expect(bool ok, const char* what) {
	printf("%s %s\n", ok ? "ok  " : "FAIL", what);
	if (!ok) ++failures;
}

static void expectStr(const QString& got, const char* want, const char* what) {
	const bool ok = got == QString::fromUtf8(want);
	printf("%s %s (got \"%s\", want \"%s\")\n", ok ? "ok  " : "FAIL", what, got.toUtf8().constData(), want);
	if (!ok) ++failures;
}

static void expectNear(double got, double want, const char* what) {
	const bool ok = std::fabs(got - want) <= 0.0001;
	printf("%s %s (got %g, want %g)\n", ok ? "ok  " : "FAIL", what, got, want);
	if (!ok) ++failures;
}

static void expectKeys(const std::vector<std::string>& got, const char* want[], size_t count, const char* what) {
	bool ok = got.size() == count;
	for (size_t i = 0; ok && i < count; ++i) ok = got[i] == want[i];
	printf("%s %s (got %d keys)\n", ok ? "ok  " : "FAIL", what, (int)got.size());
	if (!ok) {
		for (size_t i = 0; i < got.size(); ++i) printf("  got: %s\n", got[i].c_str());
		for (size_t i = 0; i < count; ++i) printf("  want: %s\n", want[i]);
		++failures;
	}
}

static QString stored(const Config& config, const char* key) {
	return QString::fromUtf8(config.str(key, "").c_str());
}

static void defaults_come_from_the_table() {
	printf("-- defaults_come_from_the_table\n");
	Config config;
	ConfigModel model(config);
	expectNear(model.num("graphics.fps_limit"), 30, "fps limit default is 30");
	expectStr(model.value("graphics.fps_limit"), "30", "fps limit value is \"30\"");
	expectStr(model.value("controls.touch"), "modern", "touch scheme default is modern");
	expect(model.flag("improvements.visible_sections"), "improvements.visible_sections defaults on");
	expect(model.flag("controls.vibration"), "controls.vibration defaults on");
	expect(!model.flag("graphics.water_reflection"), "graphics.water_reflection defaults off");
	expectStr(model.value("graphics.texture_format"), "16bit", "texture format default is 16bit");
}

static void out_of_range_values_are_clamped() {
	printf("-- out_of_range_values_are_clamped\n");
	Config config;
	config.set("controls.camera_sensitivity", "10");
	ConfigModel model(config);
	expectNear(model.num("controls.camera_sensitivity"), 3, "stored camera sensitivity 10 reads 3");
	model.setNum("audio.volume", 1.7);
	expectStr(stored(config, "audio.volume"), "1", "setNum audio.volume 1.7 stores 1");
	model.setNum("graphics.render_scale", 0.73);
	expectStr(stored(config, "graphics.render_scale"), "0.75", "setNum render_scale 0.73 stores 0.75");
}

static void unknown_choice_reads_as_default() {
	printf("-- unknown_choice_reads_as_default\n");
	Config config;
	config.set("controls.touch", "foo");
	config.set("graphics.fps_limit", "45");
	ConfigModel model(config);
	expectStr(model.value("controls.touch"), "modern", "unknown touch choice reads modern");
	expectStr(model.value("graphics.fps_limit"), "30", "fps_limit 45 reads 30");
	model.setValue("controls.touch", "foo");
	expectStr(stored(config, "controls.touch"), "foo", "setValue ignores a value not in choices");
}

static void changes_are_tracked() {
	printf("-- changes_are_tracked\n");
	Config config;
	ConfigModel model(config);
	SignalCounter counter;
	QObject::connect(&model, SIGNAL(changed()), &counter, SLOT(bump()));
	const int rev0 = model.rev();
	model.setFlag("audio.mute", true);
	expect(model.rev() == rev0 + 1, "setFlag bumps rev by 1");
	expect(counter.count == 1, "setFlag emits changed() once");
	model.setNum("audio.volume", 0.5);
	expect(model.rev() == rev0 + 2, "setNum bumps rev by 1");
	expect(counter.count == 2, "setNum emits changed() once");
	const char* both[] = { "audio.mute", "audio.volume" };
	expectKeys(model.changedKeys(), both, 2, "changed keys are audio.mute and audio.volume, sorted");
	model.setFlag("audio.mute", false);
	expect(counter.count == 3, "setting back to the old value emits changed() once");
	expect(model.rev() == rev0 + 3, "rev goes up on the change back");
	const char* onlyVolume[] = { "audio.volume" };
	expectKeys(model.changedKeys(), onlyVolume, 1, "setting audio.mute back removes it from changedKeys");
	model.setNum("audio.volume", 0.5);
	expect(counter.count == 3, "setting the same value emits nothing");
	expect(model.rev() == rev0 + 3, "setting the same value does not bump rev");
	model.clearChanges();
	expectKeys(model.changedKeys(), 0, 0, "clearChanges empties changedKeys");
}

static void unknown_key_is_never_written() {
	printf("-- unknown_key_is_never_written\n");
	Config config;
	ConfigModel model(config);
	model.setFlag("nope.key", true);
	expect(config.str("nope.key", "").empty(), "unknown key is not stored");
	expectStr(model.value("nope.key"), "", "unknown key reads empty");
	expect(!model.flag("nope.key"), "unknown flag reads false");
	expectNear(model.num("nope.key"), 0, "unknown number reads 0");
}

static void game_reads_what_the_menu_shows() {
	printf("-- game_reads_what_the_menu_shows\n");
	Config config;
	config.set("controls.camera_sensitivity", "10");
	config.set("graphics.fps_limit", "45");
	config.set("controls.touch", "foo");
	config.set("improvements.visible_sections", "yes");
	config.set("audio.volume", "0.5");
	expectNear(settingNum(config, "controls.camera_sensitivity"), 3, "settingNum clamps 10 to 3");
	expectNear(settingNum(config, "graphics.fps_limit"), 30, "settingNum reads fps_limit 45 as 30");
	expectNear(settingNum(config, "audio.volume"), 0.5, "settingNum keeps a valid value");
	expectNear(settingNum(config, "graphics.render_scale"), 1, "settingNum gives the default when unset");
	expect(settingValue(config, "controls.touch") == "modern", "settingValue reads an unknown choice as the default");
	expect(settingFlag(config, "improvements.visible_sections"), "settingFlag reads an invalid flag as the default (on)");
	expect(settingFlag(config, "controls.vibration"), "settingFlag gives the default when unset");
	expect(settingValue(config, "nope.key").empty() && !settingFlag(config, "nope.key") && settingNum(config, "nope.key") == 0.f,
	       "an unknown key reads empty, false and 0");
	ConfigModel model(config);
	expectNear(model.num("controls.camera_sensitivity"), settingNum(config, "controls.camera_sensitivity"), "the menu and the game agree");
}

int main() {
	game_reads_what_the_menu_shows();
	defaults_come_from_the_table();
	out_of_range_values_are_clamped();
	unknown_choice_reads_as_default();
	changes_are_tracked();
	unknown_key_is_never_written();
	printf("%d failures\n", failures);
	return failures ? 1 : 0;
}

#include "test_config_model.moc"
