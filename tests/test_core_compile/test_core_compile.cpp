// Builds the GLES2-free port pieces with the desktop C++03 compiler and
// touches each once. Nothing here reads or writes the user's files.
#include "Config.h"
#include "EffectParser.h"
#include "I18n.h"
#include "ImageLoader.h"
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

static int failures = 0;

static void check(bool ok, const char* what) {
	printf("%s %s\n", ok ? "ok  " : "FAIL", what);
	if (!ok) ++failures;
}

int main() {
	redbound::Config config;
	config.setNum("test.number", 1.5f);
	config.setFlag("test.flag", true);
	check(config.num("test.number") == 1.5f, "Config::num reads what setNum wrote");
	check(config.flag("test.flag"), "Config::flag reads what setFlag wrote");
	check(config.str("test.missing", "default") == "default", "Config::str falls back to the default");

	redbound::Strings strings;
	check(std::strcmp(strings.tr("menu.missing"), "menu.missing") == 0, "Strings::tr returns the key when nothing is loaded");

	redbound::Effect effect;
	check(!redbound::parseEffect("does-not-exist.fx", std::vector<std::string>(), effect), "parseEffect fails on a missing file");

	redbound::Image image;
	check(!redbound::loadImage("does-not-exist.png", image), "loadImage fails on a missing file");

	return failures == 0 ? 0 : 1;
}
