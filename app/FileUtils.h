#pragma once
#include <string>

namespace redbound {

bool isDirectory(const std::string& path);
bool fileExists(const std::string& path);
std::string parentDirectory(const std::string& path);
// `path` made absolute against `base` ('/' separators, "." and ".." collapsed);
// an absolute `path` ("/x", "F:/x") is only normalised.
std::string resolvePath(const std::string& base, const std::string& path);
// resolvePath against the C library's working directory (getcwd). On Symbian
// Qt's current directory is not the one chdir() set, so QFileInfo can't do this.
std::string absolutePath(const std::string& path);
std::string withTrailingSlash(std::string path);
std::string toLower(std::string s);
bool endsWith(const std::string& s, const std::string& suffix);

}
