#include "PlayerInput.h"
#include "../port/overlay/Config.h"
#include "../port/menu/SettingKeys.h"
#include "../port/platform/Platform.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace redbound {

static float clampUnit(float v) { return std::max(-1.f, std::min(1.f, v)); }

static float distance(float dx, float dy) { return std::sqrt(dx * dx + dy * dy); }

static float wrapAngle(float a) {
	while (a > 3.14159265f) a -= 6.2831853f;
	while (a < -3.14159265f) a += 6.2831853f;
	return a;
}

static unsigned int now() { return Platform::instance().ticksMs(); }

PlayerInput::PlayerInput()
    : m_holdYawSpeed(0.f), m_lookPendingX(0.f), m_lookPendingY(0.f), m_lastLookTime(0), m_device(Device::None),
      m_reported(Device::None), m_pending(Device::None), m_lastReport(0), m_lastTap(0), m_jumpFrames(0), m_flickTime(0.f),
      m_flickX(0.f), m_flickY(0.f), m_neutralRoll(0.f), m_neutralPitch(0.f), m_hasNeutral(false), m_gravityReady(false),
      m_recalibrate(false), m_shakeCooldown(0.f), m_wasControllable(false), m_modern(false) {
	m_gravity[0] = m_gravity[1] = m_gravity[2] = 0.f;
}

PlayerInput::Device::Type PlayerInput::takeDeviceChange() {
	if (m_pending == Device::None || m_pending == m_reported || now() - m_lastReport < 1500) return Device::None;
	m_reported = m_pending;
	m_pending = Device::None;
	m_lastReport = now();
	return m_reported;
}

std::string PlayerInput::touchScheme() {
	const std::string scheme = settingValue(Config::get(), "controls.touch");
	return scheme == "classic" || scheme == "accelerometer" ? scheme : "modern";
}

void PlayerInput::registerTap(const Finger& f, float x, float y, int width, int height) {
	const float moved = distance((x - f.startX) * width, (y - f.startY) * height);
	const unsigned int t = now();
	if (t - f.startTime >= 250 || moved >= height * 0.04f) return;
	if (m_lastTap && t - m_lastTap < 350) {
		m_jumpFrames = 6;
		m_lastTap = 0;
	} else {
		m_lastTap = t;
	}
}

void PlayerInput::resetTouch() {
	m_move.active = m_look.active = false;
	m_lookPendingX = m_lookPendingY = 0.f;
	m_holdYawSpeed = 0.f;
	m_flickTime = 0.f;
}

void PlayerInput::reloadScheme() {
	const std::string scheme = touchScheme();
	resetTouch();
	Platform::instance().setTiltEnabled(scheme == "accelerometer");
}

void PlayerInput::handleTouch(const InputEvent& e, int width, int height) {
	if (e.type == InputEvent::FOCUS_LOST) {
		resetTouch();
		return;
	}
	if (width <= 0 || height <= 0) return;
	const std::string scheme = touchScheme();
	if (scheme == "accelerometer") return;
	const float tx = e.x / width, ty = e.y / height;
	if (e.type == InputEvent::TOUCH_BEGIN) {
		if (tx < 0.12f && ty < 0.15f) return;
		Finger* f = 0;
		if (scheme == "modern") f = tx < 0.5f ? (!m_move.active ? &m_move : 0) : (!m_look.active ? &m_look : 0);
		else f = !m_move.active ? &m_move : !m_look.active ? &m_look : 0;
		if (!f) return;
		f->active = true;
		f->swiping = false;
		f->id = e.finger;
		f->startX = f->x = f->restX = tx;
		f->startY = f->y = f->restY = ty;
		f->startTime = f->restTime = now();
	} else if (e.type == InputEvent::TOUCH_MOVE) {
		Finger* f = m_move.active && e.finger == m_move.id ? &m_move : m_look.active && e.finger == m_look.id ? &m_look : 0;
		if (!f) return;
		if (f == &m_look) {
			m_lookPendingX += tx - f->x;
			m_lookPendingY += ty - f->y;
			m_lastLookTime = now();
		}
		f->x = tx;
		f->y = ty;
		if (distance((f->x - f->startX) * width, (f->y - f->startY) * height) > height * 0.06f) f->swiping = true;
		if (distance((f->x - f->restX) * width, (f->y - f->restY) * height) > height * 0.025f) {
			f->restX = f->x;
			f->restY = f->y;
			f->restTime = now();
		}
	} else if (e.type == InputEvent::TOUCH_END) {
		if (m_move.active && e.finger == m_move.id) {
			m_move.active = false;
			registerTap(m_move, tx, ty, width, height);
			const float dx = (tx - m_move.startX) * width, dy = (ty - m_move.startY) * height;
			const float moved = distance(dx, dy);
			if (moved > height * 0.06f && now() - m_move.startTime < 220) {
				m_flickTime = 0.35f;
				m_flickX = dx / moved;
				m_flickY = -dy / moved;
			}
			if (m_look.active && scheme == "classic") {
				m_move = m_look;
				m_move.startX = m_move.x;
				m_move.startY = m_move.y;
				m_move.swiping = false;
				m_look.active = false;
			}
		} else if (m_look.active && e.finger == m_look.id) {
			m_look.active = false;
			registerTap(m_look, tx, ty, width, height);
		}
	}
}

void PlayerInput::readTilt(float dt, const float a[3], float& tiltX, float& tiltY) {
	if (!m_gravityReady) {
		for (int c = 0; c < 3; ++c) m_gravity[c] = a[c];
		m_gravityReady = true;
	}
	for (int c = 0; c < 3; ++c) m_gravity[c] = m_gravity[c] * 0.85f + a[c] * 0.15f;
	const float length = std::sqrt(m_gravity[0] * m_gravity[0] + m_gravity[1] * m_gravity[1] + m_gravity[2] * m_gravity[2]);
	if (length < 5.f) return;
	float n[3];
	for (int c = 0; c < 3; ++c) n[c] = m_gravity[c] / length;
	// Platform::readTilt gives the unflipped landscape axes 1.2.0's maths expects (checked on the 808): sign +1.
	const float sign = 1.f;
	const float roll = atan2f(-sign * n[1], n[2]);
	const float pitch = atan2f(sign * n[0], n[2]);
	if (!m_hasNeutral || m_recalibrate) {
		m_neutralRoll = roll;
		m_neutralPitch = pitch;
		m_hasNeutral = true;
		m_recalibrate = false;
	}
	Config& cfg = Config::get();
	const float sensitivity = settingNum(cfg, "controls.tilt_sensitivity") / 0.35f;
	float tx = -wrapAngle(roll - m_neutralRoll) * sensitivity;
	float ty = -wrapAngle(pitch - m_neutralPitch) * sensitivity;
	if (settingFlag(cfg, "controls.tilt_invert_x")) tx = -tx;
	if (settingFlag(cfg, "controls.tilt_invert_y")) ty = -ty;
	tx = clampUnit(tx);
	ty = clampUnit(ty);
	if (std::fabs(tx) > 0.14f) tiltX = (tx - (tx > 0.f ? 0.14f : -0.14f)) / 0.86f;
	if (std::fabs(ty) > 0.08f) tiltY = (ty - (ty > 0.f ? 0.08f : -0.08f)) / 0.92f;
	m_shakeCooldown = std::max(0.f, m_shakeCooldown - dt);
	const float jx = a[0] - m_gravity[0], jy = a[1] - m_gravity[1], jz = a[2] - m_gravity[2];
	if (m_shakeCooldown <= 0.f && std::sqrt(jx * jx + jy * jy + jz * jz) > 12.f) {
		m_jumpFrames = 6;
		m_shakeCooldown = 0.7f;
	}
}

PlayerCommand PlayerInput::update(float dt, int width, int height, bool controllable) {
	Config& cfg = Config::get();
	Platform& platform = Platform::instance();
	PlayerCommand cmd;
	float forward = 0.f, turn = 0.f;
	if (platform.keyDown(KEY_W) || platform.keyDown(KEY_UP) || platform.keyDown(KEY_8)) forward += 1.f;
	if (platform.keyDown(KEY_S) || platform.keyDown(KEY_DOWN) || platform.keyDown(KEY_2)) forward -= 1.f;
	if (platform.keyDown(KEY_D) || platform.keyDown(KEY_RIGHT) || platform.keyDown(KEY_6)) turn += 1.f;
	if (platform.keyDown(KEY_A) || platform.keyDown(KEY_LEFT) || platform.keyDown(KEY_4)) turn -= 1.f;
	const bool keyboard = forward != 0.f || turn != 0.f;
	bool jump = platform.keyDown(KEY_SPACE) || platform.keyDown(KEY_5) || platform.keyDown(KEY_0) || platform.keyDown(KEY_SELECT);
	const bool keyboardJump = jump;
	const std::string scheme = touchScheme();
	if (scheme == "accelerometer") resetTouch();
	platform.setTiltEnabled(scheme == "accelerometer");
	float touchX = 0.f, touchY = 0.f, holdTarget = 0.f;
	bool touchActive = m_look.active;
	if (m_move.active) {
		touchActive = true;
		if (m_move.swiping || scheme == "modern") {
			const float radius = height * (scheme == "modern" ? 0.14f : 0.08f);
			touchX = (m_move.x - m_move.startX) * width / radius;
			touchY = -(m_move.y - m_move.startY) * height / radius;
			const float magnitude = std::sqrt(touchX * touchX + touchY * touchY);
			const float deadzone = scheme == "modern" ? 0.08f : 0.12f;
			if (magnitude < deadzone) {
				touchX = touchY = 0.f;
			} else {
				float response = std::min(1.f, (magnitude - deadzone) / (1.f - deadzone));
				if (scheme == "modern") response = std::pow(response, 1.6f);
				touchX *= response / magnitude;
				touchY *= response / magnitude;
			}
		} else if (scheme == "classic" && now() - m_move.restTime > 200) {
			holdTarget = m_move.restX > 0.5f ? 1.f : -1.f;
			m_lastLookTime = now();
		}
	}
	m_holdYawSpeed += (holdTarget * 1.8f - m_holdYawSpeed) * std::min(1.f, dt * 10.f);
	if (holdTarget == 0.f && std::fabs(m_holdYawSpeed) < 0.01f) m_holdYawSpeed = 0.f;
	if (scheme != "modern") m_lookPendingX = m_lookPendingY = 0.f;
	const float lookBlend = std::min(1.f, dt * 18.f);
	const float lookX = m_lookPendingX * lookBlend, lookY = m_lookPendingY * lookBlend;
	m_lookPendingX -= lookX;
	m_lookPendingY -= lookY;
	const float lookSensitivity = settingNum(cfg, "controls.camera_sensitivity");
	const float aspect = height > 0 ? (float)width / (float)height : 1.f;
	const float lookYaw = (lookX * 3.14159265f * 2.5f + m_holdYawSpeed * dt) * lookSensitivity;
	const float lookPitch = lookY * 2.4f / std::max(1.f, aspect * 0.5f) * lookSensitivity * (settingFlag(cfg, "controls.invert_y") ? -1.f : 1.f);
	if (m_flickTime > 0.f) {
		m_flickTime -= dt;
		touchX = m_flickX;
		touchY = m_flickY;
		touchActive = true;
	}
	if (m_jumpFrames > 0) {
		jump = true;
		--m_jumpFrames;
	}
	if (controllable && !m_wasControllable) m_recalibrate = true;
	m_wasControllable = controllable;
	float accel[3];
	const bool tilt = scheme == "accelerometer" && platform.readTilt(accel);
	if (tilt) {
		readTilt(dt, accel, touchX, touchY);
		touchActive = true;
	}
	forward = clampUnit(forward);
	turn = clampUnit(turn);
	Device::Type used = Device::None;
	if (tilt) used = Device::Tilt;
	else if (touchActive) used = Device::Touch;
	else if (keyboard || keyboardJump) used = Device::Keyboard;
	if (used != Device::None && used != m_device) {
		if (m_device != Device::None) m_pending = used;
		m_device = used;
	}
	if (touchActive) m_modern = true;
	else if (keyboard) m_modern = false;
	cmd.cameraYaw = lookYaw;
	cmd.cameraPitch = lookPitch;
	cmd.moveX = turn;
	cmd.moveY = forward;
	if (touchActive && (touchX != 0.f || touchY != 0.f)) {
		cmd.moveX = touchX;
		cmd.moveY = touchY;
	}
	if (!m_modern && touchActive) {
		turn += touchX;
		forward += touchY;
	}
	cmd.forward = forward;
	cmd.turn = turn;
	cmd.jump = jump;
	cmd.modern = m_modern;
	cmd.followPath = tilt && settingValue(cfg, "controls.tilt_camera") == "follow";
	cmd.autoFollow = scheme == "modern" && m_move.active && now() - m_lastLookTime > 1000;
	return cmd;
}

}
