#pragma once
#include <map>
#include <string>
#include <vector>

namespace redbound {

struct UiSprite { int x, y, w, h, ax, ay; };
struct UiGlyph { int x, y, w, h, advance; int left, right; };

class Ui {
public:
	Ui();
	~Ui();
	bool loadSheet(const std::string& datPath);
	bool loadFont(const std::string& datPath);
	bool loadImage(const std::string& name, const std::string& pngPath);
	void drawImage(const std::string& name, float x, float y, float alpha = 1.f, float scale = 1.f);
	bool imageSize(const std::string& name, int& w, int& h) const;

	void begin(int screenW, int screenH);
	void end();
	int width() const { return m_vw; }
	int height() const { return 480; }

	void drawSprite(const std::string& sheet, const std::string& name, float x, float y, float alpha = 1.f, float scale = 1.f);
	void drawString(const std::string& font, const std::string& text, float x, float y, int halign, int valign, float alpha = 1.f);
	int spriteWidth(const std::string& sheet, const std::string& name) const;
	int spriteHeight(const std::string& sheet, const std::string& name) const;
	int stringWidth(const std::string& font, const std::string& text) const;
	float scale() const { return m_scale; }
	bool hasSprite(const std::string& sheet, const std::string& name) const;
	void captureScreen();
	bool hasCapture() const { return m_capTex != 0 && m_haveCap; }
	void clearCapture() { m_haveCap = false; }
	void drawCaptured(float blur, float saturation, float brightness);
	bool hitSprite(const std::string& sheet, const std::string& name, float x, float y, float scale, float px, float py) const;

private:
	struct Sheet {
		unsigned tex; int tw, th; std::map<std::string, UiSprite> sprites;
		Sheet() : tex(0), tw(0), th(0) {}
	};
	struct Font {
		unsigned tex; int tw, th; int lineHeight; std::map<int, UiGlyph> glyphs;
		Font() : tex(0), tw(0), th(0), lineHeight(0) {}
	};
	struct ImageEntry {
		unsigned tex; int w, h; std::string path; bool logged;
		ImageEntry() : tex(0), w(0), h(0), logged(false) {}
	};
	typedef std::map<std::string, Sheet> SheetMap;
	typedef std::map<std::string, Font> FontMap;
	typedef std::map<std::string, ImageEntry> ImageMap;
	SheetMap m_sheets;
	FontMap m_fonts;
	ImageMap m_images;
	unsigned m_prog;
	unsigned m_blurProg, m_capTex;
	int m_capW, m_capH;
	bool m_haveCap;
	int m_uPos, m_uTex, m_uAlpha;
	int m_sw, m_sh, m_vw;
	float m_scale;
	void initGl();
	unsigned loadTexture(const std::string& png, int& w, int& h, std::vector<unsigned char>* rgbaOut = 0);
	void quad(unsigned tex, int tw, int th, int sx, int sy, int sw, int sh, float x, float y, float w, float h, float alpha);
};

}
