#include "AppContext.h"
#include "Log.h"
#include "../port/overlay/Config.h"
#include "DebImport.h"
#include "LaunchOptions.h"
#include "LevelSession.h"
#include "../port/launcher/Paths.h"
#include "../port/menu/PortMenuHost.h"
#include "../port/platform/GameApplication.h"
#include "../port/platform/GameWidget.h"
#include "../port/overlay/I18n.h"
#include "../port/platform/Platform.h"
#include <lang/Format.h>
#include <lang/Throwable.h>
#include <cstdio>
#include <string>
#include <unistd.h>
#include <vector>

using namespace redbound;

namespace {

class PrintProgress : public DebImportProgress {
public:
	void onFile(const std::string&, int n) {
		if (n % 50 == 0) printf("Import: %d files\n", n);
	}
};

}

static int importFromCommandLine(const std::string& deb) {
	const std::string dest = defaultGameDir();
	printf("Import: %s into %s...\n", deb.c_str(), dest.c_str());
	PrintProgress progress;
	const DebImportResult r = importDeb(deb, dest, &progress);
	if (!r.ok) {
		fprintf(stderr, "Import: failed: %s\n", r.error.c_str());
		return 1;
	}
	printf("Import: done, %d files (%.1f MB). Run the game without arguments to play.\n", r.files, r.bytes / 1048576.0);
	return 0;
}

static bool useImportedData(LaunchOptions& options) {
	const std::string game = defaultGameDir();
	if (!gameDataPresent(game) || chdir((game + "/data/bundles/original").c_str()) != 0) return false;
	options.levelFile = "level01.hgr";
	options.menu = true;
	options.dataDir.clear();
	options.resolveDataDir();
	return true;
}

// On the 808 the first RESIZE can be portrait and is followed by the
// landscape one once WA_LockLandscapeOrientation applies. Wait for w > h, or
// take what there is after 3 s.
static bool waitForSurface(AppContext& app) {
	Platform& platform = Platform::instance();
	const unsigned int start = platform.ticksMs();
	std::vector<InputEvent> events;
	while (platform.ticksMs() - start < 3000) {
		events.clear();
		platform.pollEvents(events);
		for (size_t i = 0; i < events.size(); ++i) {
			if (events[i].type == InputEvent::QUIT) return false;
			if (events[i].type == InputEvent::RESIZE) {
				app.width = (int)events[i].x;
				app.height = (int)events[i].y;
			}
		}
		if (app.width > app.height && app.height > 0) return true;
		usleep(10000);
	}
	printf("GL: no landscape surface after 3 s, using %dx%d\n", app.width, app.height);
	return app.width > 0 && app.height > 0;
}

int main(int argc, char** argv) {
	GameApplication qapp(argc, argv);
	Log::init(userDataDir());
	Config::get().load();
	Config::get().applyToEnvironment();
	Strings::get().load(Config::get().str("general.language", "auto"));
	LaunchOptions options;
	options.parse(std::vector<std::string>(argv + 1, argv + argc));
	if (!options.importDeb.empty()) return importFromCommandLine(options.importDeb);
	if (options.levelFile.empty() && !useImportedData(options)) {
		// Shown before the GL widget exists: the game's fonts and sprites come
		// from the import. True once data was imported.
		printf("Import: no data in %s, showing the import screen\n", defaultGameDir().c_str());
		if (!PortMenuHost::instance().execImport(true) || !useImportedData(options)) {
			printf("App: exit without game data\n");
			fflush(stdout);
			return 0;
		}
	}
	options.resolveDataDir();

	GameWidget* widget = new GameWidget;
	widget->showFullScreen();
	Platform& platform = Platform::instance();
	platform.attach(widget);
	qapp.setGameWidget(widget);
	AppContext app(&platform, 0, 0);
	app.widget = widget;
	int exitCode = 0;
	if (waitForSurface(app)) {
		widget->makeCurrent();
		printf("GL: drawing at %dx%d\n", app.width, app.height);
		for (;;) {
			SessionResult result;
			try {
				LevelSession session(app, options);
				result = session.run();
			} catch (lang::Throwable& e) {
				fprintf(stderr, "ERROR: %s\n", e.getMessage().format().c_str());
				exitCode = 2;
				break;
			}
			if (result.reload) {
				// The session is gone with all its GL objects; the same
				// options load the level again from the start.
				if (!platform.restoreContext()) {
					fprintf(stderr, "GL: no context after a loss, exiting\n");
					exitCode = 3;
					break;
				}
				continue;
			}
			if (result.reimport) {
				widget->hide();
				// The import replaces the directory the game is chdir'ed into.
				chdir(userDataDir().c_str());
				PortMenuHost::instance().execImport(false);
				// The End key during the import: quit now, without loading a level first.
				if (widget->quitQueued()) break;
				options.clearLevel();
				const bool ready = useImportedData(options);
				widget->showFullScreen();
				widget->activateWindow();
				widget->dropQueuedEvents();
				if (platform.contextLost() && !platform.restoreContext()) {
					fprintf(stderr, "GL: no context after a loss, exiting\n");
					exitCode = 3;
					break;
				}
				if (!ready) {
					printf("App: exit without game data\n");
					fflush(stdout);
					break;
				}
				continue;
			}
			if (result.quit || result.next.empty()) break;
			options.clearLevel();
			options.parse(result.next);
			printf("--- level change: %s%s%s ---\n", options.levelFile.c_str(), options.play ? " (play)" : "", options.menu ? " (menu)" : "");
		}
	}
	// Quit (End key, menu, task switcher close) ends here: the session and
	// its audio are already gone.
	platform.setTiltEnabled(false);
	qapp.setGameWidget(0);
	platform.attach(0);
	delete widget;
	printf("App: exit %d\n", exitCode);
	fflush(stdout);
	return exitCode;
}
