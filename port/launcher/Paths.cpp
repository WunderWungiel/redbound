#include "Paths.h"
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>
#ifdef QT_CORE_LIB
#include <QtGlobal>
#endif
#ifdef _WIN32
#include <direct.h>
#endif

namespace redbound {

bool makeDirectory(const std::string& path) {
#ifdef _WIN32
	return _mkdir(path.c_str()) == 0;
#else
	return mkdir(path.c_str(), 0755) == 0;
#endif
}

void makeDirectories(const std::string& path) {
	std::string current;
	for (size_t i = 0; i < path.size(); ++i) {
		const char c = path[i];
		current += c;
		// Skip "X:/" on Symbian and Windows: mkdir on a drive root fails anyway.
		if ((c == '/' || c == '\\') && current.size() > 1 && current[current.size() - 2] != ':') makeDirectory(current);
	}
	makeDirectory(path);
}

bool removeDirectoryTree(const std::string& path) {
	struct stat st;
	if (stat(path.c_str(), &st) != 0) return true;
	if (!S_ISDIR(st.st_mode)) return remove(path.c_str()) == 0;
	if (DIR* d = opendir(path.c_str())) {
		std::vector<std::string> names;
		while (struct dirent* e = readdir(d)) {
			const std::string name = e->d_name;
			if (name != "." && name != "..") names.push_back(name);
		}
		closedir(d);
		for (size_t i = 0; i < names.size(); ++i) removeDirectoryTree(path + "/" + names[i]);
	}
	return rmdir(path.c_str()) == 0;
}

static std::string fromEnv(const char* name) {
	const char* v = getenv(name);
	return v && *v ? std::string(v) : std::string();
}

#if defined(Q_OS_SYMBIAN) || defined(MEEGO_EDITION_HARMATTAN)
static bool isFile(const std::string& path) {
	struct stat st;
	return stat(path.c_str(), &st) == 0 && S_ISREG(st.st_mode);
}

static bool writable(const std::string& dir) {
	makeDirectories(dir);
	const std::string probe = dir + "/.write-test";
	FILE* f = fopen(probe.c_str(), "wb");
	if (!f) return false;
	const bool ok = fputc('x', f) != EOF;
	fclose(f);
	remove(probe.c_str());
	return ok;
}
#endif

#ifdef Q_OS_SYMBIAN
static const char* const kRoots[] = { "F:", "E:", "C:/Data" };
static const int kRootCount = 3;

static std::string findDataDir() {
	// An existing import wins, so a memory card inserted later doesn't hide it.
	for (int i = 0; i < kRootCount; ++i) {
		const std::string dir = std::string(kRoots[i]) + "/Redbound";
		if (isFile(dir + "/data/bundles/original/level01.hgr")) return dir;
	}
	for (int i = 0; i < kRootCount; ++i) {
		const std::string dir = std::string(kRoots[i]) + "/Redbound";
		if (writable(dir)) return dir;
	}
	return "C:/Data/Redbound";
}
#endif

std::string userDataDir() {
#if defined(Q_OS_SYMBIAN)
	static std::string dir;
	if (dir.empty()) dir = findDataDir();
	return dir;
#elif defined(MEEGO_EDITION_HARMATTAN)
	return "/home/user/MyDocs/Redbound";
#elif defined(_WIN32)
	const std::string appData = fromEnv("APPDATA");
	return (appData.empty() ? std::string(".") : appData) + "/redbound";
#else
	const std::string xdg = fromEnv("XDG_DATA_HOME");
	const std::string home = fromEnv("HOME");
	return (xdg.empty() ? (home.empty() ? std::string(".") : home) + "/.local/share" : xdg) + "/redbound";
#endif
}

std::string userConfigDir() {
#if defined(Q_OS_SYMBIAN) || defined(MEEGO_EDITION_HARMATTAN) || defined(_WIN32)
	return userDataDir();
#else
	const std::string xdg = fromEnv("XDG_CONFIG_HOME");
	const std::string home = fromEnv("HOME");
	return (xdg.empty() ? (home.empty() ? std::string(".") : home) + "/.config" : xdg) + "/redbound";
#endif
}

std::string picturesDir() {
#if defined(Q_OS_SYMBIAN) || defined(MEEGO_EDITION_HARMATTAN)
	return userDataDir() + "/screenshots";
#elif defined(_WIN32)
	const std::string profile = fromEnv("USERPROFILE");
	return (profile.empty() ? userDataDir() : profile + "/Pictures") + "/Redbound";
#else
	const std::string home = fromEnv("HOME");
	std::string dir = fromEnv("XDG_PICTURES_DIR");
	if (dir.empty() || dir == home) dir = (home.empty() ? std::string(".") : home) + "/Pictures";
	return dir + "/Redbound";
#endif
}

std::vector<std::string> debSearchDirs() {
	std::vector<std::string> dirs;
#if defined(Q_OS_SYMBIAN)
	static const char* const subdirs[] = { "/", "/Download/", "/Downloads/", "/Redbound/", "/Others/" };
	for (int i = 0; i < kRootCount; ++i)
		for (int j = 0; j < 5; ++j) dirs.push_back(std::string(kRoots[i]) + subdirs[j]);
#elif defined(MEEGO_EDITION_HARMATTAN)
	dirs.push_back("/home/user/MyDocs/");
	dirs.push_back("/home/user/MyDocs/Downloads/");
#else
	dirs.push_back(userDataDir() + "/");
#endif
	return dirs;
}

void setEnvironment(const char* name, const char* value) {
#ifdef _WIN32
	// "NAME=" removes the variable. MinGW g++ 4.4 has no _putenv_s.
	_putenv((std::string(name) + "=" + (value ? value : "")).c_str());
#else
	if (value) setenv(name, value, 1);
	else unsetenv(name);
#endif
}

}
