#pragma once
#include "../port/platform/Input.h"
#include <string>

namespace redbound {

struct PlayerCommand {
	PlayerCommand()
	    : forward(0.f), turn(0.f), jump(false), modern(false), moveX(0.f), moveY(0.f), cameraYaw(0.f), cameraPitch(0.f),
	      followPath(false), autoFollow(false) {}
	float forward;
	float turn;
	bool jump;
	bool modern;
	float moveX;
	float moveY;
	float cameraYaw;
	float cameraPitch;
	bool followPath;
	bool autoFollow;
};

class PlayerInput {
public:
	PlayerInput();
	static std::string touchScheme();
	struct Device { enum Type { None, Keyboard, Touch, Tilt }; };
	Device::Type takeDeviceChange();
	// Touch events in pixels of a width x height surface. FOCUS_LOST releases every finger.
	void handleTouch(const InputEvent& e, int width, int height);
	void resetTouch();
	void reloadScheme();
	void requestRecalibration() { m_recalibrate = true; }
	PlayerCommand update(float dt, int width, int height, bool controllable);
private:
	struct Finger {
		Finger() : active(false), id(0), swiping(false), startX(0), startY(0), x(0), y(0), restX(0), restY(0), startTime(0), restTime(0) {}
		bool active;
		int id;
		bool swiping;
		float startX, startY, x, y, restX, restY;
		unsigned int startTime, restTime;
	};
	Finger m_move;
	Finger m_look;
	float m_holdYawSpeed;
	float m_lookPendingX, m_lookPendingY;
	unsigned int m_lastLookTime;
	Device::Type m_device, m_reported, m_pending;
	unsigned int m_lastReport;
	unsigned int m_lastTap;
	int m_jumpFrames;
	float m_flickTime, m_flickX, m_flickY;
	float m_gravity[3];
	float m_neutralRoll, m_neutralPitch;
	bool m_hasNeutral;
	bool m_gravityReady;
	bool m_recalibrate;
	float m_shakeCooldown;
	bool m_wasControllable;
	bool m_modern;
	void readTilt(float dt, const float a[3], float& tiltX, float& tiltY);
	void registerTap(const Finger& f, float x, float y, int width, int height);
};

}
