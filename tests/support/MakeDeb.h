#pragma once
#include <string>
#include <utility>
#include <vector>

namespace redbound {

// Writes a .deb the way dpkg-deb -Zgzip does: an ar archive with
// debian-binary, control.tar.gz and data.tar.gz. `files` are (path, content)
// pairs such as ("opt/bounce/data/x.hgr", "..."); data.tar.gz gets a "./"
// directory entry for every parent folder, then the files, stored as
// "./path". Names over 100 characters use a GNU ././@LongLink 'L' entry.
bool writeTestDeb(const std::string& path, const std::vector<std::pair<std::string, std::string> >& files);

}
