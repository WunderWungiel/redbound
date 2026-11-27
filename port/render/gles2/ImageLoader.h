#pragma once
#include <stdint.h>
#include <string>
#include <vector>

namespace redbound {

struct ImageLevel {
	ImageLevel() : width(0), height(0) {}
	int width, height;
	std::vector<uint8_t> rgba;
};

struct Image {
	Image() : hasAlpha(false), verticalFlipFlag(false) {}
	std::vector<ImageLevel> levels;
	bool hasAlpha;
	bool verticalFlipFlag;
	std::string error;
};

bool loadImage(const std::string& path, Image& img);

}
