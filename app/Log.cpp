#include "Log.h"
#include "../port/launcher/Paths.h"
#include <QtCore/QtGlobal>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

#ifndef REDBOUND_VERSION
#define REDBOUND_VERSION "1.2.0"
#endif

namespace redbound {

static void messageHandler(QtMsgType type, const char* msg) {
	const char* level = type == QtWarningMsg ? "warning" : type == QtCriticalMsg ? "critical" : type == QtFatalMsg ? "fatal" : "debug";
	printf("Qt: %s: %s\n", level, msg);
	if (type == QtFatalMsg) {
		fflush(stdout);
		abort();
	}
}

static const char* platformName() {
#if defined(Q_OS_SYMBIAN)
	return "Symbian";
#elif defined(MEEGO_EDITION_HARMATTAN)
	return "Harmattan";
#elif defined(Q_OS_WIN)
	return "Windows";
#else
	return "Linux";
#endif
}

std::string Log::init(const std::string& dir) {
	makeDirectories(dir);
	const std::string path = dir + "/redbound.log";
	const std::string previous = dir + "/redbound.previous.log";
	remove(previous.c_str());
	rename(path.c_str(), previous.c_str());
	fflush(stdout);
	fflush(stderr);
	if (!freopen(path.c_str(), "w", stdout)) return std::string();
	setvbuf(stdout, 0, _IOLBF, 0);
	dup2(fileno(stdout), 2);
	setvbuf(stderr, 0, _IONBF, 0);
	qInstallMsgHandler(messageHandler);
	const time_t now = time(0);
	char stamp[64];
	strftime(stamp, sizeof(stamp), "%Y-%m-%d %H:%M:%S", localtime(&now));
	printf("Redbound %s on %s, Qt %s, started %s\n", REDBOUND_VERSION, platformName(), qVersion(), stamp);
	printf("Log: %s\n", path.c_str());
	return path;
}

}
