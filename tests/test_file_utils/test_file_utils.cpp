// resolvePath: a relative path made absolute against a base directory, with
// "." and ".." collapsed (the Symbian media server needs a plain absolute path).
#include "FileUtils.h"
#include <cstdio>
#include <string>

using namespace redbound;

static int failures = 0;

static void expect(const std::string& got, const std::string& want, const char* what) {
	const bool ok = got == want;
	printf("%s %s", ok ? "ok  " : "FAIL", what);
	if (!ok) printf(" (got '%s', want '%s')", got.c_str(), want.c_str());
	printf("\n");
	if (!ok) ++failures;
}

int main() {
	expect(resolvePath("F:/Redbound/game/data/bundles/original", "../.."), "F:/Redbound/game/data",
	       "../.. from the level folder on the phone");
	expect(resolvePath("F:/Redbound/game/data/bundles/original", "../../resources/musics/level1.mp3"),
	       "F:/Redbound/game/data/resources/musics/level1.mp3", "a file below ../..");
	expect(resolvePath("F:/Redbound", "F:/Other/x.mp3"), "F:/Other/x.mp3", "an absolute drive path is kept");
	expect(resolvePath("/home/u/game", "/tmp/x"), "/tmp/x", "an absolute POSIX path is kept");
	expect(resolvePath("C:\\Users\\me\\game", "./data/../res"), "C:/Users/me/game/res",
	       "backslashes become slashes, . and .. collapse");
	expect(resolvePath("/home/u/game/", "."), "/home/u/game", "trailing slash and . give the base");
	expect(resolvePath("F:/a", "../../x"), "F:/x", ".. stops at the drive root");
	printf("%d failures\n", failures);
	return failures ? 1 : 0;
}
