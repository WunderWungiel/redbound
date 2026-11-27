#pragma once
#include "redbound/Trigger.h"
#include "redbound/World.h"
#include <hgr/Scene.h>
#include <hgr/Node.h>
#include <hgr/TransformAnimation.h>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace redbound {

// Receives what the scene's actions ask of the rest of the game (these were
// std::function hooks before the C++03 port).
struct SceneWorldListener {
	virtual ~SceneWorldListener() {}
	virtual void spawnParticles(const std::string& prs, hgr::Node* at) = 0;
	virtual void pressure(float strength) = 0;
	virtual void playSound(const std::string& file, bool loop) = 0;
	virtual void stopSound(const std::string& file) = 0;
};

class SceneWorld : public World {
public:
	explicit SceneWorld(hgr::Scene* scene);
	~SceneWorld();

	void update(float dt);

	void registerNode(const std::string& name, hgr::Node* n) { m_nodes[name] = n; }
	std::vector<std::string> addTrigger(const std::string& name, const std::string& properties);
	int triggerState(const std::string& name) const;
	// Not owned. 0 (the default) ignores those actions.
	void setListener(SceneWorldListener* listener) { m_listener = listener; }
	int score() const { return (int)getVariable("score"); }
	int gameMode() const { return m_gameMode; }
	bool levelCompleted() const { return m_levelComplete; }

	bool takeRespawn() { const bool r = m_respawn; m_respawn = false; return r; }
	bool hasVariable(const std::string& n) const { return m_vars.count(n) != 0; }
	bool takeUpdateBallValues() { const bool r = m_updateBall; m_updateBall = false; return r; }
	struct BallRequest {
		enum Kind { ATTACH_RAIL, DETACH_RAIL, SPEED_MUL, MAX_SPEED, SET_POS, SET_GUIDE } kind;
		std::string name;
		float value;
		BallRequest() : kind(ATTACH_RAIL), value(0.f) {}
	};
	std::vector<BallRequest> takeBallRequests() { std::vector<BallRequest> r; r.swap(m_ballRequests); return r; }
	float cameraViewA() const { return m_camViewA; }
	float cameraViewB() const { return m_camViewB; }
	bool hasCameraView() const { return m_camViewSet; }
	bool takeResetBallValues() { const bool r = m_resetBall; m_resetBall = false; return r; }
	const std::string& checkpoint() const { return m_checkpoint; }
	hgr::Node* findNode(const std::string& name) const { return node(name); }
	const std::map<std::string, Trigger*>& triggers() const { return m_triggers; }

	const std::string& activeCamera() const { return m_activeCamera; }
	void setKeyDown(const std::string& key, bool down) { if (down) m_keys.insert(key); else m_keys.erase(key); }
	size_t triggerCount() const { return m_triggers.size(); }
	const std::vector<std::string>& warnings() const { return m_warnings; }
	std::vector<std::string> runningTriggers() const;
	const std::map<std::string, P(hgr::Node)>& nodes() const { return m_nodes; }
	bool isLinked(hgr::Node* n) const {
		for (hgr::Node* p = n; p; p = p->parent()) if (p == (hgr::Node*)m_scene) return true;
		return false;
	}

	float getVariable(const std::string& name) const;
	void setVariable(const std::string& name, float value) { m_vars[name] = value; }
	void setPersistentVariable(const std::string& name, float value) { m_vars[name] = value; m_persistent[name] = value; }
	void setTriggerEnabled(const std::string& trigger, bool enabled);
	void activateTrigger(const std::string& trigger);
	void link(const std::string& parent, const std::vector<std::string>& nodes);
	void unlink(const std::vector<std::string>& nodes);
	int playAnimation(const std::string& node, const std::string& anim, float start, float end, bool loop);
	void addAnimationSet(hgr::TransformAnimationSet* set) { if (set) m_animationSets.push_back(set); }
	bool animationDone(int id) const;
	int startTransform(TransformKind kind, const std::string& object, const std::string& subnode,
	                   float x, float y, float z, float duration);
	bool transformDone(int id) const;
	void setFade(float amount, int color) { m_fade = amount; m_fadeColor = color; }
	bool isKeyDown(const std::string& key) const { return m_keys.count(key) != 0; }

	float fadeAmount() const { return m_fade; }
	int fadeColor() const { return m_fadeColor; }
	bool genericAction(const std::string& name, const std::vector<std::string>& args);

private:
	struct Playing {
		P(hgr::Node) node;
		P(hgr::TransformAnimation) anim;
		float time, start, end;
		bool loop, done;
		math::float3x4 from;
		float blend, blendElapsed;
		Playing() : time(0.f), start(0.f), end(0.f), loop(false), done(false), blend(0.f), blendElapsed(0.f) {}
	};

	struct Moving {
		TransformKind kind;
		P(hgr::Node) node;
		math::float3 rate;
		float elapsed, duration;
		bool done;
		float u, v;
	};

	P(hgr::Scene) m_scene;
	std::map<int, Moving> m_moving;
	std::map<hgr::Node*, std::pair<float, float> > m_uvOffset;
	float m_fade;
	int m_fadeColor;
	std::vector<hgr::TransformAnimationSet*> m_animationSets;
	std::map<std::string, P(hgr::Node)> m_nodes;
	std::map<std::string, Trigger*> m_triggers; // owned
	std::map<std::string, float> m_vars, m_persistent;
	std::map<int, Playing> m_playing;
	int m_nextAnim;
	std::set<std::string> m_keys;
	std::string m_activeCamera;
	std::vector<std::string> m_warnings;
	std::set<std::string> m_unhandled;
	std::string m_checkpoint;
	std::string m_currentTrigger;
	int m_activateDepth;
	bool m_respawn;
	bool m_updateBall, m_resetBall;
	std::vector<BallRequest> m_ballRequests;
	float resolve(const std::string& arg) const;
	float m_camViewA, m_camViewB;
	bool m_camViewSet;
	int m_gameMode;
	bool m_levelComplete;
	SceneWorldListener* m_listener;

	hgr::Node* node(const std::string& name) const;
	void putTrigger(const std::string& name, Trigger* t);
	SceneWorld(const SceneWorld&);
	SceneWorld& operator=(const SceneWorld&);
};

}
