#pragma once
#include "../port/platform/Input.h"
#include <string>
#include <vector>

namespace redbound {

class Ui;

namespace MenuAction {
enum Type { None, Attraction, Level1, Level2, Credits, ToggleVolume, Minimize, Quit };
}

class LevelMenu {
public:
	LevelMenu() : m_page(-1), m_hover(-1), m_volumeOn(true), m_ignoreTouchUntil(0), m_closedAt(0) {}
	bool isOpen() const { return m_page >= 0; }
	void open();
	void close();
	MenuAction::Type handleEvent(const InputEvent& e, Ui& ui, int height, bool& resumed);
	void draw(Ui& ui);
	bool volumeOn() const { return m_volumeOn; }
	void setVolumeOn(bool on) { m_volumeOn = on; }
	void ignoreTouchClicksUntil(unsigned int ticks) { m_ignoreTouchUntil = ticks; }
	unsigned int closedAt() const { return m_closedAt; }
private:
	struct Button {
		Button(const std::string& s, float bx, float by, MenuAction::Type a) : sprite(s), x(bx), y(by), action(a) {}
		std::string sprite;
		float x, y;
		MenuAction::Type action;
	};
	int m_page;
	int m_hover;
	bool m_volumeOn;
	unsigned int m_ignoreTouchUntil;
	unsigned int m_closedAt;
	std::vector<Button> m_buttons;
	void layout(float width);
	MenuAction::Type activate(int index, bool& resumed);
};

}
