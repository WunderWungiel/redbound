#pragma once
#include <string>
#include <utility>
#include <vector>

namespace redbound {

struct LaunchOptions {
	std::string dataDir;
	std::string levelFile;
	std::string cameraName;
	std::string screenshot;
	std::string importDeb;
	int frames;
	int width;
	int height;
	bool play;
	bool menu;
	bool fromMenu;
	bool dev;
	std::vector<std::pair<std::string, float> > variables;

	LaunchOptions() : frames(0), width(800), height(480), play(false), menu(false), fromMenu(false), dev(false) {}

	void parse(const std::vector<std::string>& args);
	void clearLevel();
	void resolveDataDir();
	std::string shaderDir() const;
	std::string textureDir() const;
	std::string particleDir() const;
	std::string levelDir() const;
};

}
