#include "LevelMenu.h"
#include "Ui.h"
#include "../port/platform/Platform.h"

namespace redbound {

static const int CARD_FIRST = 4;

void LevelMenu::open() {
	m_page = 0;
	m_hover = -1;
}

void LevelMenu::close() {
	m_page = -1;
	m_closedAt = Platform::instance().ticksMs();
}

void LevelMenu::layout(float width) {
	m_buttons.clear();
	m_buttons.push_back(Button("MENU_TASK_SWITCHER", 0.f, 0.f, MenuAction::Minimize));
	m_buttons.push_back(Button(m_volumeOn ? "MENU_VOLUME_ON" : "MENU_VOLUME_OFF", 0.f, 0.f, MenuAction::ToggleVolume));
	m_buttons.push_back(Button(m_page == 0 ? "MENU_HELP" : "", 0.f, 0.f, m_page == 0 ? MenuAction::Credits : MenuAction::None));
	m_buttons.push_back(Button("MENU_EXIT", width, 0.f, MenuAction::Quit));
	if (m_page == 0) {
		const float cy = 243.f, gap = 256.f;
		m_buttons.push_back(Button("MENU_LEVEL_ATTRACTION", width * 0.5f - gap, cy, MenuAction::Attraction));
		m_buttons.push_back(Button("MENU_LEVEL_1", width * 0.5f, cy, MenuAction::Level1));
		m_buttons.push_back(Button("MENU_LEVEL_2", width * 0.5f + gap, cy, MenuAction::Level2));
	}
}

MenuAction::Type LevelMenu::activate(int index, bool& resumed) {
	if (index < 0 || index >= (int)m_buttons.size()) return MenuAction::None;
	const MenuAction::Type action = m_buttons[index].action;
	if (action == MenuAction::Credits) {
		m_page = 1;
		m_hover = -1;
	} else if (action == MenuAction::ToggleVolume) {
		m_volumeOn = !m_volumeOn;
	}
	(void)resumed;
	return action;
}

MenuAction::Type LevelMenu::handleEvent(const InputEvent& e, Ui& ui, int height, bool& resumed) {
	resumed = false;
	if (!isOpen()) return MenuAction::None;
	layout((float)ui.width());
	const float scale = height / 480.f;
	const bool ghostTouch = e.type == InputEvent::TOUCH_BEGIN && e.timeMs < m_ignoreTouchUntil;
	if (!ghostTouch && (e.type == InputEvent::TOUCH_MOVE || e.type == InputEvent::TOUCH_BEGIN)) {
		const float mx = e.x / scale, my = e.y / scale;
		m_hover = -1;
		for (size_t i = 0; i < m_buttons.size(); ++i)
			if (!m_buttons[i].sprite.empty() && ui.hitSprite("MENU", m_buttons[i].sprite, m_buttons[i].x, m_buttons[i].y, 1.f, mx, my)) m_hover = (int)i;
		if (e.type == InputEvent::TOUCH_BEGIN) {
			if (m_page == 1 && m_hover < 0) m_page = 0;
			else if (m_page == 0 && m_hover < 0) { close(); resumed = true; }
			else return activate(m_hover, resumed);
		}
		return MenuAction::None;
	}
	if (e.type == InputEvent::KEY_PRESS) {
		const Key key = e.key;
		if (key == KEY_P || key == KEY_BACK || key == KEY_MENU) {
			if (m_page == 1) m_page = 0;
			else { close(); resumed = true; }
		} else if (m_page == 0 && (key == KEY_LEFT || key == KEY_RIGHT)) {
			const int card = m_hover >= CARD_FIRST ? m_hover - CARD_FIRST : -1;
			m_hover = CARD_FIRST + (key == KEY_LEFT ? (card < 0 ? 2 : (card + 2) % 3) : (card < 0 ? 0 : (card + 1) % 3));
		} else if (key == KEY_SELECT || key == KEY_SPACE) {
			return activate(m_hover, resumed);
		}
	}
	return MenuAction::None;
}

void LevelMenu::draw(Ui& ui) {
	if (!isOpen()) return;
	const float width = (float)ui.width();
	layout(width);
	if (m_page == 1) ui.drawSprite("MENU", "MENU_CREDITS", (width - 800.f) * 0.5f, 0.f);
	for (size_t i = 0; i < m_buttons.size(); ++i) {
		const Button& b = m_buttons[i];
		if (b.sprite.empty()) continue;
		ui.drawSprite("MENU", b.sprite, b.x, b.y, 1.f, (int)i == m_hover ? 1.06f : 1.f);
	}
}

}
