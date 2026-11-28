#include "FileUtils.h"
#include <cctype>
#include <unistd.h>
#include <vector>
#include <sys/stat.h>

namespace redbound {

bool isDirectory(const std::string& path) {
	struct stat st;
	return stat(path.c_str(), &st) == 0 && S_ISDIR(st.st_mode);
}

bool fileExists(const std::string& path) {
	struct stat st;
	return stat(path.c_str(), &st) == 0;
}

std::string parentDirectory(const std::string& path) {
	const size_t i = path.find_last_of('/');
	return i == std::string::npos ? std::string(".") : path.substr(0, i);
}

std::string resolvePath(const std::string& base, const std::string& path) {
	std::string p = path, b = base;
	for (size_t i = 0; i < p.size(); ++i)
		if (p[i] == '\\') p[i] = '/';
	for (size_t i = 0; i < b.size(); ++i)
		if (b[i] == '\\') b[i] = '/';
	const bool absolute = (p.size() >= 2 && p[1] == ':') || (!p.empty() && p[0] == '/');
	const std::string full = absolute ? p : b + "/" + p;
	// Root: "F:" (drive) or "" (POSIX "/"), then the segments.
	std::string root;
	size_t i = 0;
	if (full.size() >= 2 && full[1] == ':') {
		root = full.substr(0, 2);
		i = 2;
	}
	std::vector<std::string> parts;
	while (i <= full.size()) {
		size_t j = full.find('/', i);
		if (j == std::string::npos) j = full.size();
		const std::string seg = full.substr(i, j - i);
		if (seg == "..") {
			if (!parts.empty()) parts.pop_back();
		} else if (!seg.empty() && seg != ".") {
			parts.push_back(seg);
		}
		i = j + 1;
	}
	std::string out = root;
	for (size_t k = 0; k < parts.size(); ++k) out += "/" + parts[k];
	return parts.empty() ? out + "/" : out;
}

std::string absolutePath(const std::string& path) {
	char cwd[1024];
	if (!getcwd(cwd, sizeof(cwd))) return path;
	return resolvePath(cwd, path);
}

std::string withTrailingSlash(std::string path) {
	if (!path.empty() && path[path.size() - 1] != '/') path += '/';
	return path;
}

std::string toLower(std::string s) {
	for (size_t i = 0; i < s.size(); ++i) s[i] = (char)tolower((unsigned char)s[i]);
	return s;
}

bool endsWith(const std::string& s, const std::string& suffix) {
	return s.size() >= suffix.size() && s.compare(s.size() - suffix.size(), suffix.size(), suffix) == 0;
}


}
