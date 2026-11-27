#pragma once
#include "SceneWorld.h"
#include "redbound/Physics.h"
#include <hgr/Scene.h>
#include <hgr/Camera.h>
#include <gr/Context.h>
#include <string>
#include "redbound/Rail.h"
#include <vector>

namespace redbound {

// Sound requests from the ball (a std::function hook before the C++03 port).
struct BallControllerListener {
	virtual ~BallControllerListener() {}
	virtual void playSound(const std::string& file, float volume) = 0;
};

// Water surface height under (x, z), used to keep the camera above water.
struct WaterQuery {
	virtual ~WaterQuery() {}
	virtual bool surfaceAt(float x, float z, float& height) const = 0;
};

class BallController {
public:
	BallController(hgr::Scene* scene, SceneWorld* world);

	void setFormInfo(const std::string& csv);
	void setBallModel(hgr::Node* model);
	void createShadow(gr::Context* ctx);
	void spawn();
	void addSphereTrigger(const std::string& trigger, hgr::Node* at, float radius);
	void addObjectShadow(hgr::Node* shadow, hgr::Node* owner, bool onlyNearGround = false);

	void update(float dt, float forward, float turn, bool jump);
	void setModernInput(bool modern, float mx, float my, float camYaw, float camPitch, bool followPath = false, bool autoFollow = false) {
		m_modernReq = modern; m_mx = mx; m_my = my; m_dCamYaw += camYaw; m_dCamPitch += camPitch; m_followPath = followPath; m_autoFollow = autoFollow;
	}
	bool modern() const { return m_modern; }
	bool controllable() const;

	void spawnAt(const std::string& nodeName);
	void updateChaseCamera(hgr::Camera* cam, float dt);

	const Ball& ball() const { return m_ball; }
	void loadRails();
	bool onRail() const { return m_rail >= 0; }
	bool hasRails() const { return !m_rails.empty(); }
	math::float3 modelCenter() const { return math::float3(m_modelOffset.x, m_modelOffset.y, m_modelOffset.z); }
	float railDistance() const { return m_railDistance; }
	void resetRailDistance() { m_railDistance = 0.f; }
	// Not owned. 0 (the default) plays no ball sounds.
	void setListener(BallControllerListener* listener) { m_listener = listener; }
	const CollisionWorld& collision() const { return m_world; }
	std::string spawnInfo;

private:
	struct Volume {
		std::string trigger;
		P(hgr::Node) node;
		bool sphere;
		float radius;
		math::float3 boxMin, boxMax;
		bool inside;
	};
	P(hgr::Scene) m_scene;
	SceneWorld* m_sw;
	CollisionWorld m_world;
	Ball m_ball;
	P(hgr::Node) m_model;
	std::vector<Volume> m_volumes;
	Vec3 m_camPos, m_camLook;
	bool m_camInit;
	Vec3 m_heading;
	Vec3 m_modelOffset;
	std::string m_bodyName;
	float m_yaw;
	float m_impactCooldown;
	float m_roll;
	P(hgr::Node) m_body;
	P(hgr::Node) m_shadow;
	bool m_ownShadow;
	math::float3x4 m_shadowRest;
	P(hgr::Node) m_camPosNode, m_camLookNode;
	P(hgr::Node) m_eyes;
	math::float3x4 m_eyesRest;
	math::float3 m_faceLocal;
	math::float3 m_ballCenterLocal;
	Vec3 m_lastCam;
	bool m_haveCam;
	void updateEyes();
	struct Rail {
		std::string name, deathplane, next;
		RailTrack track;
		float force, forwardDir;
		Rail() : force(1000.f), forwardDir(1.f) {}
	};
	std::vector<Rail> m_rails;
	int m_rail;
	float m_railS;
	float m_railDistance;
	float m_railMaxSpeed;
	float m_railDt;
	float m_railAirTime;
	std::vector<Vec3> m_trail;
	std::vector<float> m_trailS;
	int m_trailTick;
	bool m_railDead;
	RailSample m_railSample;
	int findRail(const std::string& name) const;
	void processRequests();
	void railInput(float turn, BallInput& in);
	bool m_cinematic;
	Vec3 m_cinematicCam;
	Vec3 m_eyeDir;
	float m_eyeDt;
	Vec3 m_camUp;
	bool m_modernReq, m_modern;
	bool m_followPath;
	bool m_autoFollow;
	struct Guide {
		std::string name;
		RailTrack track, position, lookAt;
	};
	std::vector<Guide> m_guides;
	int m_guide;
	float m_guideS;
	bool m_useGuide;
	std::string m_cameraBlocker, m_lastCameraBlocker;
	const WaterQuery* m_waterQuery;
public:
	void setGuidedCamera(bool on) { m_useGuide = on; }
	// Not owned; 0 turns the water check off.
	void setWaterQuery(const WaterQuery* query) { m_waterQuery = query; }
	bool hasGuide() const { return m_guide >= 0; }
private:
	float m_autoFollowBlend;
	float m_eyeDistLocal;
	float m_mx, m_my, m_dCamYaw, m_dCamPitch;
	float m_camYaw, m_camPitch;
	struct ObjShadow {
		P(hgr::Node) shadow; P(hgr::Node) owner; math::float3x4 rest; bool traced; bool onlyNearGround;
		ObjShadow() : traced(false), onlyNearGround(false) {}
	};
	std::vector<ObjShadow> m_objShadows;
	void updateObjectShadows();
	std::string m_shadowName;
	BallParams m_formDefaults;
	bool m_hasForm;
	BallControllerListener* m_listener;
	void publishBallValues(const BallParams& p);
	void readBallValues();
	void updateShadow();
	math::float3x4 m_bodyRest;

	void buildCollision();
	void checkVolumes();
	bool insideVolume(const Volume& v, const Vec3& p) const;
};

}
