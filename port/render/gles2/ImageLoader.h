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

// 16-bit texture data for small-memory GPUs: 565 for opaque textures,
// 4444 (R in the top nibble, A in the bottom one) for textures with alpha.
void convertRgba8ToRgb565(const unsigned char* src, int pixels, unsigned short* dst);
void convertRgba8ToRgba4444(const unsigned char* src, int pixels, unsigned short* dst);

// True when every pixel's alpha is 255.
bool isOpaque(const ImageLevel& level);

// Divides the size by `scale` (1 or 2; other values do nothing). A mip chain
// drops its first level, whose successor already is half size; a single level
// is box-filtered (2x2 average, edges clamped).
void scaleImage(Image& img, int scale);

}
