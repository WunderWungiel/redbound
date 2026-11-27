#pragma once
#include <string>
#include <vector>

namespace redbound {

bool makeDirectory(const std::string& path);
void makeDirectories(const std::string& path);
// Removes a file, or a directory and everything in it. True if nothing is
// left at path afterwards (also when there was nothing to begin with).
bool removeDirectoryTree(const std::string& path);
// Game data, config.ini, the log and the scores all live here. Symbian: the
// first writable of F:/Redbound, E:/Redbound, C:/Data/Redbound, except that a
// directory that already holds imported game data wins. Harmattan:
// /home/user/MyDocs/Redbound.
std::string userDataDir();
std::string userConfigDir();
std::string picturesDir();
// Folders searched for the original game's .deb, each ending with '/'.
std::vector<std::string> debSearchDirs();
void setEnvironment(const char* name, const char* value);

}
