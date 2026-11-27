#pragma once
#include <string>

namespace redbound {

namespace Log {
// Sends stdout, stderr and Qt's messages to <dir>/redbound.log (the previous
// run's log becomes redbound.previous.log). Returns the log path, or "" if
// the file could not be opened.
std::string init(const std::string& dir);
}

}
