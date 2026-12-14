#pragma once

namespace redbound {

struct InputEvent;
class Ui;

// The gear drawn on the pause screen's top right corner. It opens the port
// menu; the original pause screen never sees the touch that hits it.
class PortMenuButton {
public:
	void load(Ui& ui);
	void draw(Ui& ui) const;
	bool hit(const InputEvent& e, const Ui& ui, int width, int height) const;
};

}
