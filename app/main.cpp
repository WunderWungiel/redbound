#include "AppContext.h"
#include "Log.h"
#include "../port/overlay/Config.h"
#include "DebImport.h"
#include "LaunchOptions.h"
#include "LevelSession.h"
#include "../port/launcher/Paths.h"
#include "../port/platform/GameWidget.h"
#include "../port/platform/Platform.h"
#include <QtGui/QApplication>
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

// Task 0 FINDINGS: the first RESIZE can be portrait and is followed by the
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
	QApplication qapp(argc, argv);
	Log::init(userDataDir());
	Config::get().load();
	Config::get().applyToEnvironment();
	LaunchOptions options;
	options.parse(std::vector<std::string>(argv + 1, argv + argc));
	if (!options.importDeb.empty()) return importFromCommandLine(options.importDeb);
	if (options.levelFile.empty() && !useImportedData(options)) {
		// Task 8 shows the import page here.
		printf("Import: no data in %s; copy an imported data/ folder there (the import screen comes in Task 8)\n", defaultGameDir().c_str());
		return 0;
	}
	options.resolveDataDir();

	GameWidget* widget = new GameWidget;
	widget->showFullScreen();
	Platform& platform = Platform::instance();
	platform.attach(widget);
	AppContext app(&platform, 0, 0);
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
			if (result.quit || result.next.empty()) break;
			options.clearLevel();
			options.parse(result.next);
			printf("--- level change: %s%s%s ---\n", options.levelFile.c_str(), options.play ? " (play)" : "", options.menu ? " (menu)" : "");
		}
	}
	platform.setTiltEnabled(false);
	platform.attach(0);
	delete widget;
	printf("App: exit %d\n", exitCode);
	fflush(stdout);
	return exitCode;
}
