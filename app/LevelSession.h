#pragma once
#include "SceneTarget.h"
#include "AmbientSounds.h"
#include "FadeOverlay.h"
#include "FrameLimiter.h"
#include "Hud.h"
#include "LaunchOptions.h"
#include "LevelMenu.h"
#include "PlayerInput.h"
#include "PortMenuButton.h"
#include "SceneSetup.h"
#include "SkyRenderer.h"
#include "BallController.h"
#include "SceneWorld.h"
#include <lang/Object.h>
#include <math/float3.h>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace gr { class GLES2_Context; }
namespace hgr { class DefaultResourceManager; class Scene; class Camera; class Dummy; class ParticleSystem; }

namespace redbound {

struct AppContext;
struct PortMenuResult;
class Audio;
class Ui;
class WaterReflection;

struct SessionResult {
	SessionResult() : quit(false), reload(false), reimport(false) {}
	bool quit;
	// The GL context was lost: run the same level again from the start.
	bool reload;
	// Show the import screen and start again at the attract menu (Task 6).
	bool reimport;
	std::vector<std::string> next;
};

class LevelSession : private SceneWorldListener, private BallControllerListener {
public:
	LevelSession(AppContext& app, const LaunchOptions& options);
	~LevelSession();
	SessionResult run();
private:
	struct WaterAdapter : public WaterQuery {
		WaterAdapter() : water(0) {}
		bool surfaceAt(float x, float z, float& height) const;
		WaterReflection* water;
	};
	LevelSession(const LevelSession&);
	LevelSession& operator=(const LevelSession&);

	AppContext& m_app;
	LaunchOptions m_options;
	P(gr::GLES2_Context) m_ctx;
	P(hgr::DefaultResourceManager) m_resources;
	std::auto_ptr<Ui> m_ui;
	bool m_hasUi;
	P(hgr::Scene) m_scene;
	std::vector<LibraryObject> m_libraryObjects;
	std::vector<hgr::Node*> m_helpers;
	std::vector<hgr::Camera*> m_cameras;
	std::auto_ptr<Audio> m_audio;
	AmbientSounds m_ambient;
	std::auto_ptr<SceneWorld> m_world;
	std::auto_ptr<BallController> m_player;
	P(hgr::Dummy) m_ballRoot;
	std::auto_ptr<WaterReflection> m_water;
	WaterAdapter m_waterQuery;
	P(hgr::Camera) m_camera;
	SkyRenderer m_sky;
	FadeOverlay m_fade;
	Hud m_hud;
	LevelMenu m_menu;
	PortMenuButton m_portButton;
	PlayerInput m_input;
	FrameLimiter m_limiter;
	std::vector<std::pair<P(hgr::ParticleSystem), float> > m_particles;
	std::string m_boostParticles;
	unsigned m_clearColor;
	SessionResult m_result;
	bool m_running;
	bool m_results;
	bool m_needCapture;
	float m_completeTimer;
	bool m_boostWas;
	std::vector<int> m_fingersDown;
	bool m_orientationLocked;
	P(hgr::Scene) m_ballScene;
	SceneTarget m_sceneTarget;
	float m_fps, m_fpsTime;
	int m_fpsFrames;
	bool m_freeFly;
	bool m_followGameCamera;
	bool m_helpersVisible;
	int m_devCamera;
	float m_yaw, m_pitch;
	math::float3 m_position;
	std::string m_lastRunning;
	int m_frame;
	float m_baseFov;

	// SceneWorldListener
	void spawnParticles(const std::string& file, hgr::Node* at);
	void pressure(float strength);
	void playSound(const std::string& file, bool loop);
	void stopSound(const std::string& file);
	// BallControllerListener
	void playSound(const std::string& file, float volume);

	void showLoadingScreen();
	void loadScene();
	void setupWorld();
	void setupPlayer();
	void applyModelPose(hgr::Scene* ballScene);
	void setupCamera();
	void handleEvents();
	bool handlePauseEvent(const InputEvent& e);
	void pauseForBackground();
	void openPortMenu();
	void applyPortMenuResult(const PortMenuResult& result);
	void handleMenuAction(MenuAction::Type action);
	void handleDevKey(Key key);
	void update(float dt, float realDt);
	void updateWorld(float dt);
	void updatePlayer(float dt);
	void updateFreeCamera(float dt);
	void spawnBoostParticles();
	hgr::Camera* activeCamera();
	void render(float realDt, bool paused, bool liveBlur);
	void requestLevel(const std::vector<std::string>& args);
};

}
