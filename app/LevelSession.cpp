#include "LevelSession.h"
#include "AppContext.h"
#include "Audio.h"
#include "../port/overlay/Config.h"
#include "FileUtils.h"
#include "FrameLimiter.h"
#include "GLES2.h"
#include "Ui.h"
#include "WaterReflection.h"
#include "../port/menu/PortMenuApi.h"
#include "../port/menu/PortMenuHost.h"
#include "../port/platform/Platform.h"
#include <hgr/Camera.h>
#include <hgr/DefaultResourceManager.h>
#include <hgr/Dummy.h>
#include <hgr/Mesh.h>
#include <hgr/ParticleSystem.h>
#include <hgr/Scene.h>
#include <hgr/SceneInputStream.h>
#include <hgr/TransformAnimation.h>
#include <hgr/TransformAnimationSet.h>
#include <hgr/UserPropertySet.h>
#include <io/FileInputStream.h>
#include <lang/Format.h>
#include <lang/Hashtable.h>
#include <lang/Throwable.h>
#include <math/float3x3.h>
#include <math/quaternion.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dirent.h>
#include <unistd.h>
#include <QtCore/QtGlobal>

namespace redbound {

static void swapWindow(void*) { Platform::instance().swapBuffers(); }

static bool traceEnabled() { return getenv("REDBOUND_TRACE") != 0; }

static bool hasChangedKey(const std::vector<std::string>& keys, const char* key) {
	for (size_t i = 0; i < keys.size(); ++i)
		if (keys[i] == key) return true;
	return false;
}

static bool hasChangedAudioKey(const std::vector<std::string>& keys) {
	for (size_t i = 0; i < keys.size(); ++i)
		if (keys[i].compare(0, 6, "audio.") == 0) return true;
	return false;
}

static void applyAudioSettings(Audio& audio) {
	Config& c = Config::get();
	audio.setMuted(c.flag("audio.mute", false));
	audio.setMasterVolume(c.num("audio.volume", 1.f));
	audio.setMusicMuted(c.flag("audio.music_mute", false));
	audio.setMusicVolume(c.num("audio.music_volume", 1.f));
	audio.setSoundsMuted(c.flag("audio.sounds_mute", false));
	audio.setSoundsVolume(c.num("audio.sounds_volume", 1.f));
}

static std::vector<std::string> levelArgs(const char* mode, const std::string& file) {
	std::vector<std::string> args;
	args.push_back(mode);
	args.push_back("--from-menu");
	args.push_back(file);
	return args;
}

bool LevelSession::WaterAdapter::surfaceAt(float x, float z, float& height) const { return water && water->surfaceAt(x, z, height); }

LevelSession::LevelSession(AppContext& app, const LaunchOptions& options)
    : m_app(app), m_options(options), m_hasUi(false), m_limiter((int)Config::get().num("graphics.fps_limit", 30.f)),
      m_clearColor(0xFF6688AAu), m_running(true), m_results(false), m_needCapture(false),
      m_completeTimer(0.f), m_boostWas(false), m_orientationLocked(false), m_fps(0.f), m_fpsTime(0.f), m_fpsFrames(0), m_freeFly(false),
      m_followGameCamera(true), m_helpersVisible(false), m_devCamera(-1), m_yaw(0.f), m_pitch(0.f), m_position(0, 200, -600), m_frame(0),
      m_baseFov(-1.f) {}

LevelSession::~LevelSession() {}

void LevelSession::requestLevel(const std::vector<std::string>& args) {
	m_result.next = args;
	m_running = false;
}

void LevelSession::showLoadingScreen() {
	m_ui.reset(new Ui);
	const std::string& data = m_options.dataDir;
	if (!data.empty()) {
		m_hasUi = m_ui->loadSheet(data + "/resources/images/MENU.dat");
		m_ui->loadSheet(data + "/resources/images/INGAME.dat");
		m_ui->loadSheet(data + "/resources/images/LOADING.dat");
		m_ui->loadFont(data + "/resources/localization/FONT.dat");
		m_ui->loadFont(data + "/resources/localization/FONT_YELLOW.dat");
	}
	if (!m_hasUi) return;
	m_portButton.load(*m_ui);
	glViewport(0, 0, m_app.width, m_app.height);
	glClearColor(1.f, 1.f, 1.f, 1.f);
	glClear(GL_COLOR_BUFFER_BIT);
	m_ui->begin(m_app.width, m_app.height);
	if (!m_options.fromMenu) m_ui->drawSprite("LOADING", "LOADING_ROVIO", m_ui->width() * 0.5f, 225.f);
	m_ui->drawSprite("LOADING", "LOADING_TEXT", m_ui->width() - 135.f, 451.f);
	m_ui->end();
	m_app.platform->swapBuffers();
}

void LevelSession::loadScene() {
	m_ctx = new gr::GLES2_Context(m_app.width, m_app.height, swapWindow, 0);
	m_ctx->configureTextures(Config::get().str("graphics.texture_format", "16bit") != "32bit",
	                         (int)Config::get().num("graphics.texture_scale", 1.f));
	{
		io::FileInputStream in(m_options.levelFile.c_str());
		hgr::SceneInputStream header(&in);
		m_ctx->setPlatformId((int)header.platform());
	}
	m_ctx->setShaderDir(m_options.shaderDir());
	m_ctx->setTextureDir(m_options.textureDir());
	m_resources = new hgr::DefaultResourceManager(m_ctx);
	showLoadingScreen();
	const unsigned int start = m_app.platform->ticksMs();
	m_scene = new hgr::Scene(m_ctx, m_options.levelFile.c_str(), m_resources, m_options.textureDir().c_str(), m_options.shaderDir().c_str(),
	                         m_options.particleDir().c_str());
	printf("Level: loaded in %u ms | textures: %d ok, %d failed | effects: %d ok, %d fallback\n", m_app.platform->ticksMs() - start,
	       m_ctx->texturesLoaded, m_ctx->texturesFailed, m_ctx->effectsLoaded, m_ctx->effectsFallback);
	loadLibraryObjects(m_scene, m_ctx, m_resources, m_options, m_libraryObjects);
	applyFog(m_scene, m_ctx);
	m_helpers = hideHelperNodes(m_scene);
	m_cameras = collectCameras(m_scene);
	m_clearColor = backgroundColor(m_scene);
	m_audio.reset(new Audio);
	if (!getenv("REDBOUND_NO_AUDIO") && !m_options.dataDir.empty()) m_audio->init(m_options.dataDir);
	applyAudioSettings(*m_audio);
	m_ambient.load(m_scene, *m_audio);
	if (m_options.menu || (m_options.fromMenu && m_options.play && m_options.levelFile.find("level01") != std::string::npos)) m_hud.startLogo();
}

void LevelSession::spawnParticles(const std::string& file, hgr::Node* at) {
	try {
		hgr::ParticleSystem* source = m_resources->getParticleSystem((m_options.particleDir() + file).c_str(), m_options.textureDir().c_str(),
		                                                             m_options.shaderDir().c_str());
		if (!source) return;
		P(hgr::ParticleSystem) ps = new hgr::ParticleSystem(*source);
		ps->setTransform(at->worldTransform());
		ps->linkTo(m_scene);
		m_particles.push_back(std::make_pair(ps, 8.f));
	} catch (lang::Throwable& e) {
		fprintf(stderr, "Particles: '%s': %s\n", file.c_str(), e.getMessage().format().c_str());
	}
}

void LevelSession::pressure(float strength) {
	if (!Config::get().flag("controls.vibration", true)) return;
	const int ms = (int)std::max(30.f, std::min(250.f, 45.f * strength));
	m_app.platform->vibrate(0.6f, ms);
}

void LevelSession::playSound(const std::string& file, bool loop) { m_audio->play(file, loop); }

void LevelSession::stopSound(const std::string& file) { m_audio->stop(file); }

void LevelSession::playSound(const std::string& file, float volume) { m_audio->play(file, false, volume); }

void LevelSession::setupWorld() {
	m_world.reset(new SceneWorld(m_scene));
	if (m_options.menu) m_world->setVariable("attraction", 1.f);
	for (size_t i = 0; i < m_options.variables.size(); ++i) m_world->setVariable(m_options.variables[i].first, m_options.variables[i].second);
	int collectables = 0;
	for (size_t i = 0; i < m_libraryObjects.size(); ++i) {
		LibraryObject& object = m_libraryObjects[i];
		if (object.properties.find("a01") == std::string::npos) continue;
		m_world->registerNode(object.marker, object.visual);
		std::string props = object.properties;
		for (size_t at = props.find(",this"); at != std::string::npos; at = props.find(",this", at + 1)) {
			const char next = at + 5 < props.size() ? props[at + 5] : '\n';
			if (next == '\n' || next == '\r' || next == ',') props.replace(at + 1, 4, object.marker);
		}
		m_world->addTrigger(object.trigger, props);
		if (props.find("item=collectable") != std::string::npos) ++collectables;
	}
	m_hud.setCollectableTotal(collectables);
	m_world->setListener(this);
	printf("Logic: %d triggers, %d warnings\n", (int)m_world->triggerCount(), (int)m_world->warnings().size());
	for (size_t i = 0; i < m_world->warnings().size() && i < 10; ++i) printf("  warning: %s\n", m_world->warnings()[i].c_str());
}

void LevelSession::applyModelPose(hgr::Scene* ballScene) {
	hgr::TransformAnimationSet* animations = ballScene->transformAnimations();
	hgr::Node* eyes = m_ballRoot->findNodeByNameFromSubtree("G_bounce_lookat_eyes");
	if (!animations || !eyes) return;
	for (lang::HashtableIterator<lang::String, P(hgr::TransformAnimation)> it = animations->begin(); it != animations->end(); ++it) {
		hgr::Node* node = m_ballRoot->findNodeByNameFromSubtree(it.key().c_str());
		if (!node || !it.value()) continue;
		bool insideEyes = false;
		for (hgr::Node* q = node; q && !insideEyes; q = q->parent()) insideEyes = q == eyes;
		if (!insideEyes) continue;
		math::float3 position, scale;
		math::quaternion rotation;
		it.value()->eval(0.f, &position, &rotation, &scale);
		math::float3x4 tm(math::float3x3(rotation), position);
		for (int r = 0; r < 3; ++r) {
			tm(r, 0) *= scale.x;
			tm(r, 1) *= scale.y;
			tm(r, 2) *= scale.z;
		}
		node->setTransform(tm);
	}
}

void LevelSession::setupPlayer() {
	P(hgr::Scene) ballScene = new hgr::Scene(m_ctx, (m_options.dataDir + "/resources/models/bounce.hgr").c_str(), m_resources,
	                                         m_options.textureDir().c_str(), m_options.shaderDir().c_str(), m_options.particleDir().c_str());
	m_ballRoot = new hgr::Dummy;
	m_ballRoot->setName("player");
	std::vector<P(hgr::Node)> children;
	for (hgr::Node* c = ballScene->firstChild(); c; c = c->next(ballScene))
		if (c->parent() == (hgr::Node*)ballScene) children.push_back(c);
	for (size_t i = 0; i < children.size(); ++i) children[i]->linkTo(m_ballRoot);
	m_ballRoot->linkTo(m_scene);
	m_player.reset(new BallController(m_scene, m_world.get()));
	for (size_t i = 0; i < m_libraryObjects.size(); ++i) {
		LibraryObject& object = m_libraryObjects[i];
		const bool noShadow = object.properties.find("shadow=0") != std::string::npos;
		std::vector<hgr::Node*> shadows;
		for (hgr::Node* c = object.visual; c; c = c->next(object.visual))
			if (c->classId() == hgr::Node::NODE_MESH && toLower(c->name().c_str()).find("shadow") != std::string::npos) shadows.push_back(c);
		for (size_t s = 0; s < shadows.size(); ++s) m_player->addObjectShadow(shadows[s], object.visual, noShadow);
		if (object.properties.find("a01") != std::string::npos) {
			const size_t at = object.properties.find("radius=");
			const float radius = at != std::string::npos ? (float)atof(object.properties.c_str() + at + 7) : 60.f;
			m_player->addSphereTrigger(object.trigger, object.visual, radius);
		}
	}
	if (hgr::UserPropertySet* props = ballScene->userProperties())
		if (props->containsKey("D_forminfo")) {
			const std::string text = props->get("D_forminfo").c_str();
			const size_t eq = text.find('=');
			if (eq != std::string::npos) {
				std::string v = text.substr(eq + 1);
				m_player->setFormInfo(v.substr(0, v.find_first_of("\r\n")));
			}
		}
	m_ballScene = ballScene;
	m_world->addAnimationSet(ballScene->transformAnimations());
	if (hgr::UserPropertySet* props = ballScene->userProperties()) {
		static const char* const eyeNames[] = { "T_bounce_lookat_eyes_anim01", "T_bounce_lookat_eyes_anim02" };
		int eyeTriggers = 0;
		for (int i = 0; i < 2; ++i) {
			const char* name = eyeNames[i];
			if (!props->containsKey(name) || m_world->triggerState(name) >= 0) continue;
			m_world->addTrigger(name, props->get(name).c_str());
			m_world->setTriggerEnabled(name, true);
			m_world->activateTrigger(name);
			++eyeTriggers;
		}
		if (eyeTriggers) printf("Ball: %d eye animation triggers (blinking, eyebrows)\n", eyeTriggers);
	}
	applyModelPose(ballScene);
	m_player->setBallModel(m_ballRoot);
	m_player->createShadow(m_ctx);
	m_player->setListener(this);
	if (m_world->triggerState("T_butterflyanim") >= 0) m_world->activateTrigger("T_butterflyanim");
	m_player->loadRails();
	if (m_player->hasRails()) {
		if (hgr::UserPropertySet* props = m_scene->userProperties())
			for (lang::HashtableIterator<lang::String, lang::String> it = props->begin(); it != props->end(); ++it)
				if (std::string(it.value().c_str()).find("skybox=1") != std::string::npos)
					if (hgr::Node* sky = m_scene->findNodeByName(it.key()))
						if (m_sky.init(sky))
							for (hgr::Node* c = sky; c; c = c->next(sky)) c->setEnabled(false);
		if (DIR* dir = opendir(m_options.particleDir().c_str())) {
			while (struct dirent* entry = readdir(dir)) {
				const std::string name = entry->d_name, lower = toLower(name);
				if (lower.find("boost") != std::string::npos && endsWith(lower, ".prs")) m_boostParticles = name;
			}
			closedir(dir);
		}
	}
	m_world->registerNode("G_ballforms", m_ballRoot.ptr());
	if (m_world->triggerState("T_restartLevel") >= 0) {
		m_world->setTriggerEnabled("T_restartLevel", true);
		m_world->activateTrigger("T_restartLevel");
	}
	m_player->spawn();
	printf("%s\n", m_player->spawnInfo.c_str());
}

void LevelSession::setupCamera() {
	m_camera = new hgr::Camera;
	m_camera->setName("view");
	m_camera->setHorizontalFov(1.3f);
	m_camera->setFront(1.f);
	m_camera->setBack(100000.f);
	m_camera->linkTo(m_scene);
	for (size_t i = 0; i < m_cameras.size(); ++i) {
		hgr::Camera* c = m_cameras[i];
		const std::string name = c->name().c_str();
		if ((!m_options.cameraName.empty() && name == m_options.cameraName) || (m_options.cameraName.empty() && name.find("startcamera") != std::string::npos)) {
			const math::float3x4 w = c->worldTransform();
			m_position = w.translation();
			const math::float3 forward = w.getColumn(2);
			m_yaw = atan2f(forward.x, forward.z);
			m_pitch = asinf(std::max(-1.f, std::min(1.f, forward.y)));
		}
	}
}

void LevelSession::pauseForBackground() {
	if (!m_audio->paused()) printf("App: in the background, game paused and audio muted\n");
	m_audio->setPaused(true);
	if (m_hasUi && (m_options.menu || m_options.fromMenu) && m_player.get() && !m_results && !m_menu.isOpen()) {
		m_menu.open();
		if (!m_ui->hasCapture()) m_needCapture = true;
	}
}

bool LevelSession::handlePauseEvent(const InputEvent& e) {
	if (!m_hasUi || !(m_options.menu || m_options.fromMenu) || m_menu.isOpen()) return false;
	const bool touchPause = e.type == InputEvent::TOUCH_BEGIN &&
	                        (!m_player.get() || m_results || (e.x < m_app.width * 0.12f && e.y < m_app.height * 0.15f));
	const bool keyPause = e.type == InputEvent::KEY_PRESS && !e.repeat &&
	                      (e.key == KEY_P || e.key == KEY_MENU || (m_results && e.key == KEY_SELECT));
	if (!touchPause && !keyPause) return false;
	m_menu.open();
	if (!m_ui->hasCapture()) m_needCapture = true;
	return true;
}

void LevelSession::openPortMenu() {
	printf("Menu: opened from the pause screen\n");
	const bool wasPaused = m_audio->paused();
	m_audio->setPaused(true);
	const PortMenuResult result = PortMenuHost::instance().exec(m_app.widget);
	applyPortMenuResult(result);
	m_audio->setPaused(wasPaused);
	m_ui->clearCapture();
	m_needCapture = true;
}

void LevelSession::applyPortMenuResult(const PortMenuResult& r) {
	if (r.quit) {
		m_result.quit = true;
		m_running = false;
	}
	if (r.reimport) {
		m_result.reimport = true;
		m_running = false;
	}
	if (hasChangedAudioKey(r.changedKeys)) {
		applyAudioSettings(*m_audio);
		if (!m_menu.volumeOn()) m_audio->setMuted(true);
	}
	if (hasChangedKey(r.changedKeys, "controls.touch")) m_input.reloadScheme();
	if (hasChangedKey(r.changedKeys, "graphics.fps_limit"))
		m_limiter.setLimit((int)Config::get().num("graphics.fps_limit", 30.f));
	if (hasChangedKey(r.changedKeys, "graphics.water_reflection"))
		m_water->enabled = Config::get().flag("graphics.water_reflection", false);
	if (hasChangedKey(r.changedKeys, "improvements.visible_sections")) Config::get().applyToEnvironment();
	if (r.recalibrate) m_input.requestRecalibration();
	if (m_running && m_app.platform->contextLost()) {
		printf("GL: context lost, reloading level\n");
		m_result.reload = true;
		m_running = false;
	}
}

void LevelSession::handleMenuAction(MenuAction::Type action) {
	const std::string dir = m_options.levelDir();
	switch (action) {
	case MenuAction::Attraction: requestLevel(levelArgs("--menu", dir + "level01.hgr")); break;
	case MenuAction::Level1: requestLevel(levelArgs("--play", dir + "level01.hgr")); break;
	case MenuAction::Level2: requestLevel(levelArgs("--play", dir + "level02.hgr")); break;
	case MenuAction::ToggleVolume: m_audio->setMuted(!m_menu.volumeOn()); break;
	case MenuAction::Minimize: m_app.platform->minimize(); break;
	case MenuAction::Quit: m_result.quit = true; m_running = false; break;
	default: break;
	}
}

void LevelSession::handleDevKey(Key key) {
	if (key == KEY_TAB && !m_cameras.empty()) {
		m_devCamera = m_devCamera + 1 >= (int)m_cameras.size() ? -1 : m_devCamera + 1;
		printf("Camera: %s\n", m_devCamera < 0 ? "free" : m_cameras[m_devCamera]->name().c_str());
	} else if (key == KEY_F3) {
		m_helpersVisible = !m_helpersVisible;
		for (size_t i = 0; i < m_helpers.size(); ++i) m_helpers[i]->setEnabled(m_helpersVisible);
	} else if (key == KEY_F4) {
		if (m_player.get()) m_freeFly = !m_freeFly;
		m_followGameCamera = !m_followGameCamera;
	} else if (key == KEY_F5) {
		m_water->enabled = !m_water->enabled;
	} else if (key == KEY_R && m_player.get()) {
		m_player->spawn();
	} else if (key == KEY_F12) {
		char name[64];
		snprintf(name, sizeof(name), "screenshot-%u.png", m_app.platform->ticksMs());
		if (m_ctx->saveScreenshot(name)) printf("Screenshot: saved %s\n", name);
	}
}

void LevelSession::handleEvents() {
	std::vector<InputEvent> events;
	m_app.platform->pollEvents(events);
	for (size_t i = 0; i < events.size(); ++i) {
		const InputEvent& e = events[i];
		if (e.type == InputEvent::FOCUS_LOST) {
			m_fingersDown.clear();
			m_input.resetTouch();
			pauseForBackground();
			continue;
		}
		if (e.type == InputEvent::FOCUS_GAINED) {
			if (m_app.platform->contextLost()) {
				printf("GL: context lost, reloading level\n");
				m_result.reload = true;
				m_running = false;
				return;
			}
			if (m_audio->paused()) {
				m_audio->setPaused(false);
				printf("App: back in the foreground, audio resumed\n");
			}
			continue;
		}
		if (e.type == InputEvent::QUIT) {
			m_result.quit = true;
			m_running = false;
			continue;
		}
		if (e.type == InputEvent::RESIZE) {
			const int w = (int)e.x, h = (int)e.y;
			if (w > 0 && h > 0 && (w != m_app.width || h != m_app.height)) {
				m_app.width = w;
				m_app.height = h;
				m_ctx->resize(w, h);
			}
			continue;
		}
		if (m_menu.isOpen() && m_hasUi && m_portButton.hit(e, *m_ui, m_app.width, m_app.height)) {
			openPortMenu();
			continue;
		}
		if (e.type == InputEvent::TOUCH_BEGIN) {
			if (std::find(m_fingersDown.begin(), m_fingersDown.end(), e.finger) == m_fingersDown.end()) m_fingersDown.push_back(e.finger);
		} else if (e.type == InputEvent::TOUCH_END) {
			m_fingersDown.erase(std::remove(m_fingersDown.begin(), m_fingersDown.end(), e.finger), m_fingersDown.end());
		}
		if (m_player.get() && !m_menu.isOpen() && !m_results) m_input.handleTouch(e, m_app.width, m_app.height);
		if (handlePauseEvent(e)) continue;
		if (m_menu.isOpen() && m_hasUi) {
			const bool pointer = e.type == InputEvent::TOUCH_MOVE || e.type == InputEvent::TOUCH_BEGIN;
			const bool key = e.type == InputEvent::KEY_PRESS;
			if (pointer || key) {
				bool resumed = false;
				const MenuAction::Type action = m_menu.handleEvent(e, *m_ui, m_app.height, resumed);
				if (resumed) {
					m_input.requestRecalibration();
					if (!m_results) m_ui->clearCapture();
				}
				handleMenuAction(action);
				if (pointer || e.key != KEY_F12) continue;
			}
		}
		if (e.type == InputEvent::KEY_PRESS && !e.repeat && m_options.dev) handleDevKey(e.key);
	}
}

void LevelSession::updateWorld(float dt) {
	Platform& p = *m_app.platform;
	const bool tap = !m_fingersDown.empty() || p.keyDown(KEY_SPACE) || p.keyDown(KEY_5) || p.keyDown(KEY_0) || p.keyDown(KEY_SELECT);
	m_world->setKeyDown("lmouse", tap);
	const bool arcadeOver = m_player.get() && m_player->onRail() && m_world->levelCompleted();
	if (!arcadeOver) m_world->update(dt);
	if (!traceEnabled()) return;
	std::string running;
	const std::vector<std::string> triggers = m_world->runningTriggers();
	for (size_t i = 0; i < triggers.size(); ++i) running += (i ? ", " : "") + triggers[i];
	if (running != m_lastRunning) {
		printf("[trace] running triggers: %s\n", running.empty() ? "(none)" : running.c_str());
		m_lastRunning = running;
	}
}

void LevelSession::updatePlayer(float dt) {
	const PlayerCommand cmd = m_input.update(dt, m_app.width, m_app.height, m_player->controllable());
	const bool tilt = PlayerInput::touchScheme() == "accelerometer";
	if (tilt != m_orientationLocked) {
		m_orientationLocked = tilt;
		if (tilt) m_input.requestRecalibration();
	}
	m_player->setGuidedCamera(tilt);
	m_player->setModernInput(cmd.modern, cmd.moveX, cmd.moveY, cmd.cameraYaw, cmd.cameraPitch, cmd.followPath, cmd.autoFollow);
	m_player->update(dt, cmd.forward, cmd.turn, cmd.jump);
	m_player->updateChaseCamera(m_camera, dt);
	m_position = m_camera->worldTransform().translation();
	const math::float3 dir = m_camera->worldTransform().getColumn(2);
	m_yaw = atan2f(dir.x, dir.z);
	m_pitch = asinf(std::max(-1.f, std::min(1.f, dir.y)));
}

void LevelSession::updateFreeCamera(float dt) {
	Platform& p = *m_app.platform;
	if (p.keyDown(KEY_LEFT)) m_yaw -= 1.5f * dt;
	if (p.keyDown(KEY_RIGHT)) m_yaw += 1.5f * dt;
	if (p.keyDown(KEY_UP)) m_pitch += 1.2f * dt;
	if (p.keyDown(KEY_DOWN)) m_pitch -= 1.2f * dt;
	m_pitch = std::max(-1.5f, std::min(1.5f, m_pitch));
	const math::float3 forward(sinf(m_yaw) * cosf(m_pitch), sinf(m_pitch), cosf(m_yaw) * cosf(m_pitch));
	const math::float3 right(cosf(m_yaw), 0, -sinf(m_yaw));
	const float speed = 400.f * dt;
	if (p.keyDown(KEY_W)) m_position += forward * speed;
	if (p.keyDown(KEY_S)) m_position -= forward * speed;
	if (p.keyDown(KEY_D)) m_position += right * speed;
	if (p.keyDown(KEY_A)) m_position -= right * speed;
	m_camera->setPosition(m_position);
	m_camera->lookAt(m_position + forward);
}

void LevelSession::spawnBoostParticles() {
	if (!m_player.get() || m_boostParticles.empty()) return;
	const bool boost = m_world->getVariable("boost") != 0.f;
	if (boost && !m_boostWas) {
		try {
			hgr::ParticleSystem* source = m_resources->getParticleSystem((m_options.particleDir() + m_boostParticles).c_str(),
			                                                             m_options.textureDir().c_str(), m_options.shaderDir().c_str());
			if (source) {
				P(hgr::ParticleSystem) ps = new hgr::ParticleSystem(*source);
				math::float3x4 tm(1.f);
				tm.setTranslation(m_player->modelCenter());
				ps->setTransform(tm);
				ps->linkTo(m_ballRoot);
				m_particles.push_back(std::make_pair(ps, 3.f));
			}
		} catch (lang::Throwable& e) {
			fprintf(stderr, "Particles: '%s': %s\n", m_boostParticles.c_str(), e.getMessage().format().c_str());
		}
	}
	m_boostWas = boost;
}

hgr::Camera* LevelSession::activeCamera() {
	hgr::Camera* cam = m_devCamera < 0 ? (hgr::Camera*)m_camera : m_cameras[m_devCamera];
	if (m_followGameCamera && !m_world->activeCamera().empty())
		for (size_t i = 0; i < m_cameras.size(); ++i)
			if (m_world->activeCamera() == m_cameras[i]->name().c_str()) cam = m_cameras[i];
	if (m_player.get() && !m_freeFly && (m_world->activeCamera().empty() || m_world->activeCamera() == "camera")) cam = m_camera;
	if (m_player.get() && cam == m_camera && m_world->hasVariable("fov")) {
		if (m_baseFov < 0.f) m_baseFov = m_camera->horizontalFov();
		const float want = m_baseFov + m_world->getVariable("fov") * 3.14159265f / 180.f;
		if (std::fabs(m_camera->horizontalFov() - want) > 1e-3f) m_camera->setHorizontalFov(std::min(want, 2.6f));
	}
	return cam;
}

void LevelSession::update(float dt, float realDt) {
	for (hgr::Node* n = m_scene->firstChild(); n; n = n->next(m_scene))
		if (n->classId() == hgr::Node::NODE_PARTICLESYSTEM) static_cast<hgr::ParticleSystem*>(n)->update(dt);
	for (size_t i = 0; i < m_particles.size();) {
		m_particles[i].second -= dt;
		if (m_particles[i].second <= 0.f) {
			m_particles[i].first->unlink();
			m_particles.erase(m_particles.begin() + i);
		} else ++i;
	}
	math::float3 listener = m_camera->worldTransform().translation();
	if (m_player.get()) listener = math::float3(m_player->ball().position.x, m_player->ball().position.y, m_player->ball().position.z);
	m_ambient.update(m_scene, *m_audio, listener);
	if (m_world->levelCompleted() && !m_results && m_hasUi) {
		m_completeTimer += realDt;
		const float wait = (m_player.get() && m_player->onRail()) ? 0.f : 1.5f;
		if (m_completeTimer >= wait) {
			m_results = true;
			m_hud.startResults();
			m_ui->clearCapture();
			m_needCapture = true;
		}
	}
	updateWorld(dt);
	if (m_player.get() && !m_freeFly) updatePlayer(dt);
	else updateFreeCamera(dt);
	spawnBoostParticles();
}

void LevelSession::render(float realDt, bool paused, bool liveBlur) {
	hgr::Camera* cam = activeCamera();
	const int w = m_app.width, h = m_app.height;
	const float scale = std::max(0.5f, std::min(1.f, Config::get().num("graphics.render_scale", 1.f)));
	const int sw = std::max(1, (int)(w * scale)), sh = std::max(1, (int)(h * scale));
	const bool scaled = scale < 0.99f && m_sceneTarget.begin(sw, sh);
	const int rw = scaled ? sw : w, rh = scaled ? sh : h;
	if (scaled) m_ctx->setDefaultFramebuffer(m_sceneTarget.framebuffer(), sw, sh);
	m_ctx->beginScene();
	m_water->update(cam, rw, rh, m_ctx->time, 0xFF6688AA);
	m_ctx->setViewport(gr::Rect(0, 0, rw, rh));
	m_ctx->clear(m_clearColor);
	m_sky.draw(cam, rw, rh);
	cam->render(m_ctx);
	if (scaled) {
		m_ctx->setDefaultFramebuffer(0);
		m_sceneTarget.end(w, h);
		m_ctx->setViewport(gr::Rect(0, 0, w, h));
	}
	if (m_followGameCamera) m_fade.draw(m_world->fadeAmount(), m_world->fadeColor() == 0);
	if (m_hasUi) {
		Ui& ui = *m_ui;
		if (m_needCapture) {
			ui.begin(w, h);
			ui.captureScreen();
			ui.end();
			m_needCapture = false;
		}
		if ((paused || liveBlur) && ui.hasCapture()) {
			ui.begin(w, h);
			ui.drawCaptured(4.f, 1.f, 0.6f);
			ui.end();
		}
		ui.begin(w, h);
		m_hud.draw(ui, *m_world, m_player.get(), paused, m_results, m_menu.isOpen(), realDt);
		m_hud.drawLogo(ui, paused, realDt);
		if (Config::get().flag("graphics.show_fps", false)) {
			// The number only: the original fonts have no "FPS" label.
			char fps[32];
			snprintf(fps, sizeof(fps), "%d", (int)(m_fps + 0.5f));
			ui.drawString("FONT", fps, ui.width() - 18.f, ui.height() - 22.f, 2, 1);
		}
		m_menu.draw(ui);
		if (m_menu.isOpen()) m_portButton.draw(ui);
		ui.end();
	}
	m_ctx->endScene();
}

SessionResult LevelSession::run() {
	loadScene();
	setupWorld();
	if (m_options.play && !m_options.dataDir.empty()) {
		try {
			setupPlayer();
		} catch (lang::Throwable& e) {
			fprintf(stderr, "Ball: could not load the ball: %s\n", e.getMessage().format().c_str());
			m_player.reset();
		}
	}
	m_water.reset(new WaterReflection(m_ctx, m_scene));
#ifdef Q_OS_SYMBIAN
	const bool waterDefault = false; // a second scene pass at half size; too slow on Symbian GPUs
#else
	const bool waterDefault = true;
#endif
	m_water->enabled = Config::get().flag("graphics.water_reflection", waterDefault);
	if (m_player.get()) {
		m_waterQuery.water = m_water.get();
		m_player->setWaterQuery(&m_waterQuery);
	}
	setupCamera();
	printf("GL: textures total %.1f MB\n", m_ctx->textureBytes / (1024.f * 1024.f));
	m_app.platform->setScreenSaverInhibited(true);
	m_limiter.setLimit((int)Config::get().num("graphics.fps_limit", 30.f));
	unsigned int last = m_app.platform->ticksMs();
	// Perf: averages over 5 s of drawn frames (update, render, present, limiter sleep).
	unsigned int perfStart = last, perfFrames = 0, perfUpdate = 0, perfRender = 0, perfPresent = 0, perfSleep = 0;
	while (m_running) {
		handleEvents();
		if (!m_running) break;
		// Hidden: no update, no drawing, no swap; pollEvents waits up to
		// 100 ms per turn while hidden.
		if (!m_app.platform->isActive()) {
			last = m_app.platform->ticksMs();
			perfStart = last;
			perfFrames = perfUpdate = perfRender = perfPresent = perfSleep = 0;
			continue;
		}
		switch (m_input.takeDeviceChange()) {
		case PlayerInput::Device::Keyboard: printf("Input: keys\n"); break;
		case PlayerInput::Device::Touch: printf("Input: touch\n"); break;
		case PlayerInput::Device::Tilt: printf("Input: tilt\n"); break;
		default: break;
		}
		const unsigned int now = m_app.platform->ticksMs();
		const float realDt = std::min(0.1f, (now - last) / 1000.f);
		m_fpsFrames++;
		m_fpsTime += (now - last) / 1000.f;
		if (m_fpsTime >= 0.5f) {
			m_fps = m_fpsFrames / m_fpsTime;
			m_fpsFrames = 0;
			m_fpsTime = 0.f;
		}
		last = now;
		const bool paused = m_menu.isOpen() && m_player.get() && !m_results;
		const bool liveBlur = (m_menu.isOpen() || m_results) && !paused;
		if (liveBlur && m_hasUi) m_needCapture = true;
		const float dt = paused ? 0.f : realDt;
		m_ctx->time += dt;
		update(dt, realDt);
		const unsigned int updated = m_app.platform->ticksMs();
		render(realDt, paused, liveBlur);
		const unsigned int rendered = m_app.platform->ticksMs();
		const unsigned int pause = m_limiter.sleepMs(rendered);
		if (pause) usleep(pause * 1000);
		const unsigned int slept = m_app.platform->ticksMs();
		++m_frame;
		if (!m_options.screenshot.empty() && m_frame >= (m_options.frames > 0 ? m_options.frames : 3)) {
			printf(m_ctx->saveScreenshot(m_options.screenshot) ? "Screenshot: %s\n" : "Screenshot: could not save %s\n", m_options.screenshot.c_str());
			m_result.quit = true;
			m_running = false;
		} else if (m_options.frames > 0 && m_frame >= m_options.frames) {
			m_result.quit = true;
			m_running = false;
		}
		m_ctx->present();
		const unsigned int presented = m_app.platform->ticksMs();
		// Graphics memory can run out while we are in front too (GOOM).
		if (m_running && m_app.platform->swapFailed() && m_app.platform->contextLost()) {
			printf("GL: context lost, reloading level\n");
			m_result.reload = true;
			m_running = false;
		}
		++perfFrames;
		perfUpdate += updated - now;
		perfRender += rendered - updated;
		perfSleep += slept - rendered;
		perfPresent += presented - slept;
		if (presented - perfStart >= 5000) {
			const float n = (float)perfFrames;
			printf("Perf: %.1f fps, frame %.1f ms (update %.1f, render %.1f, present %.1f, limiter %.1f), textures %.1f MB\n",
			       perfFrames * 1000.f / (presented - perfStart), (presented - perfStart) / n, perfUpdate / n, perfRender / n,
			       perfPresent / n, perfSleep / n, m_ctx->textureBytes / (1024.f * 1024.f));
			perfStart = presented;
			perfFrames = perfUpdate = perfRender = perfPresent = perfSleep = 0;
		}
	}
	m_app.platform->setScreenSaverInhibited(false);
	return m_result;
}

}
