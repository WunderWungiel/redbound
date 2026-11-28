// 16-bit texture conversions and graphics.texture_scale 2 (half resolution).
#include "ImageLoader.h"
#include <cstdio>

using namespace redbound;

static int failures = 0;

static void expect(unsigned got, unsigned want, const char* what) {
	const bool ok = got == want;
	printf("%s %s", ok ? "ok  " : "FAIL", what);
	if (!ok) printf(" (got 0x%04x / %u, want 0x%04x / %u)", got, got, want, want);
	printf("\n");
	if (!ok) ++failures;
}

static ImageLevel level(int w, int h) {
	ImageLevel l;
	l.width = w;
	l.height = h;
	l.rgba.resize((size_t)w * h * 4);
	for (int i = 0; i < w * h * 4; ++i) l.rgba[i] = (uint8_t)(i * 7 + 3);
	return l;
}

int main() {
	const unsigned char red[4] = { 255, 0, 0, 255 }, green[4] = { 0, 255, 0, 255 }, clear[4] = { 255, 255, 255, 0 };
	const unsigned char two[8] = { 0, 0, 255, 255, 255, 255, 255, 255 };
	unsigned short out[2] = { 0, 0 };
	convertRgba8ToRgb565(red, 1, out);
	expect(out[0], 0xF800, "565: red");
	convertRgba8ToRgb565(green, 1, out);
	expect(out[0], 0x07E0, "565: green");
	convertRgba8ToRgb565(two, 2, out);
	expect(out[0], 0x001F, "565: first of two pixels (blue)");
	expect(out[1], 0xFFFF, "565: second of two pixels (white)");
	convertRgba8ToRgba4444(clear, 1, out);
	expect(out[0], 0xFFF0, "4444: transparent white");
	convertRgba8ToRgba4444(red, 1, out);
	expect(out[0], 0xF00F, "4444: red");

	// One level: box-filtered to half size.
	Image img;
	img.levels.push_back(level(4, 4));
	const ImageLevel src = img.levels[0];
	scaleImage(img, 2);
	expect((unsigned)img.levels.size(), 1, "scale 2, one level: still one level");
	expect((unsigned)img.levels[0].width, 2, "scale 2: 4x4 becomes 2 wide");
	expect((unsigned)img.levels[0].height, 2, "scale 2: 4x4 becomes 2 high");
	expect((unsigned)img.levels[0].rgba.size(), 2 * 2 * 4, "scale 2: 2x2 RGBA bytes");
	for (int c = 0; c < 4; ++c) {
		const unsigned sum = src.rgba[c] + src.rgba[4 + c] + src.rgba[16 + c] + src.rgba[20 + c];
		char what[64];
		snprintf(what, sizeof(what), "scale 2: top-left channel %d is the 2x2 average", c);
		expect(img.levels[0].rgba[c], (sum + 2) / 4, what);
	}
	{
		const unsigned sum = src.rgba[40 + 1] + src.rgba[44 + 1] + src.rgba[56 + 1] + src.rgba[60 + 1];
		expect(img.levels[0].rgba[12 + 1], (sum + 2) / 4, "scale 2: bottom-right green is the 2x2 average");
	}

	// A mip chain: the first level is dropped, the next one is already half size.
	Image chain;
	chain.levels.push_back(level(4, 4));
	chain.levels.push_back(level(2, 2));
	chain.levels.push_back(level(1, 1));
	const ImageLevel second = chain.levels[1];
	scaleImage(chain, 2);
	expect((unsigned)chain.levels.size(), 2, "scale 2, mip chain: one level fewer");
	expect((unsigned)chain.levels[0].width, 2, "scale 2, mip chain: starts at 2x2");
	expect(chain.levels[0].rgba == second.rgba, 1, "scale 2, mip chain: level 1 kept as is");

	// Odd and 1-pixel sizes do not read past the image.
	Image thin;
	thin.levels.push_back(level(3, 1));
	scaleImage(thin, 2);
	expect((unsigned)thin.levels[0].width, 1, "scale 2: 3x1 becomes 1 wide");
	expect((unsigned)thin.levels[0].height, 1, "scale 2: 3x1 stays 1 high");

	Image same;
	same.levels.push_back(level(4, 4));
	scaleImage(same, 1);
	expect((unsigned)same.levels[0].width, 4, "scale 1: unchanged");

	expect(isOpaque(src) ? 1 : 0, 0, "isOpaque: varied alpha");
	ImageLevel solid = level(2, 2);
	for (int i = 3; i < 16; i += 4) solid.rgba[i] = 255;
	expect(isOpaque(solid) ? 1 : 0, 1, "isOpaque: all alpha 255");

	printf("%d failures\n", failures);
	return failures ? 1 : 0;
}
