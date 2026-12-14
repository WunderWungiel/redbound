#include "PortMenuButton.h"
#include "Ui.h"
#include "../port/platform/Input.h"
#include "../port/launcher/Paths.h"
#include <cstdio>
#include <string>
#include <vector>
#ifdef QT_CORE_LIB
#include <QtCore/QCoreApplication>
#endif

namespace redbound {

namespace {

const char* const kImageName = "settings";
const char* const kImageFile = "settings.png";
const float kButtonSize = 48.f;
const float kMargin = 12.f;
const float kHitSlop = 12.f;
const float kAlpha = 0.85f;

bool fileExists(const std::string& path) {
	FILE* f = fopen(path.c_str(), "rb");
	if (!f) return false;
	fclose(f);
	return true;
}

std::vector<std::string> searchDirs() {
	std::vector<std::string> dirs;
	dirs.push_back(userConfigDir() + "/ui/");
#ifdef QT_CORE_LIB
	// The application's own directory (on Symbian its private directory).
	if (QCoreApplication::instance())
		dirs.push_back(std::string(QCoreApplication::applicationDirPath().toUtf8().constData()) + "/assets/ui/");
#endif
#ifdef REDBOUND_UI_DIR
	dirs.push_back(std::string(REDBOUND_UI_DIR) + "/");
#endif
	return dirs;
}

std::string primaryPath() {
#ifdef QT_CORE_LIB
	if (QCoreApplication::instance())
		return std::string(QCoreApplication::applicationDirPath().toUtf8().constData()) + "/assets/ui/" + kImageFile;
#endif
	const std::vector<std::string> dirs = searchDirs();
	return dirs.empty() ? std::string(kImageFile) : dirs[0] + kImageFile;
}

}

void PortMenuButton::load(Ui& ui) {
	const std::vector<std::string> dirs = searchDirs();
	for (size_t i = 0; i < dirs.size(); ++i) {
		const std::string path = dirs[i] + kImageFile;
		if (fileExists(path) && ui.loadImage(kImageName, path)) return;
	}
	// Remember the canonical path so draw() logs "UI: no image <path>" once.
	ui.loadImage(kImageName, primaryPath());
}

void PortMenuButton::draw(Ui& ui) const {
	int w = 0, h = 0;
	const bool loaded = ui.imageSize(kImageName, w, h);
	const float scale = loaded && w > 0 ? kButtonSize / (float)w : 1.f;
	float buttonHeight = kButtonSize;
	if (loaded && w > 0) buttonHeight = kButtonSize * h / (float)w;
	const float x = (float)ui.width() - kMargin - kButtonSize;
	const float y = (float)ui.height() - kMargin - buttonHeight;
	ui.drawImage(kImageName, x, y, kAlpha, scale);
}

bool PortMenuButton::hit(const InputEvent& e, const Ui& ui, int width, int height) const {
	if (e.type != InputEvent::TOUCH_BEGIN) return false;
	const float scale = height > 0 ? height / 480.f : 1.f;
	const float vx = e.x / scale, vy = e.y / scale;
	const float vw = width > 0 ? width / scale : (float)ui.width();
	const float vh = (float)ui.height();
	int w = 0, h = 0;
	float buttonHeight = kButtonSize;
	if (ui.imageSize(kImageName, w, h) && w > 0) buttonHeight = kButtonSize * h / (float)w;
	const float x = vw - kMargin - kButtonSize;
	const float y = vh - kMargin - buttonHeight;
	return vx >= x - kHitSlop && vx <= x + kButtonSize + kHitSlop &&
	       vy >= y - kHitSlop && vy <= y + buttonHeight + kHitSlop;
}

}
