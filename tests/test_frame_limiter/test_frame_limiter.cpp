// FrameLimiter keeps the average frame time at 1000/fps although the sleep
// it asks for overshoots (Symbian's usleep wakes up late: 808 log, level 2
// asked ~11 ms and slept ~18 ms, so a 30 fps limit gave 24.5 fps).
#include "FrameLimiter.h"
#include <cmath>
#include <cstdio>

using namespace redbound;

static int failures = 0;

static void expectNear(double got, double want, double tolerance, const char* what) {
	const bool ok = std::fabs(got - want) <= tolerance;
	printf("%s %s (got %.2f, want %.2f +- %.2f)\n", ok ? "ok  " : "FAIL", what, got, want, tolerance);
	if (!ok) ++failures;
}

// Sleeps wake up on the next 1/64 s tick, plus 2 ms.
static unsigned coarseSleep(unsigned ms) { return ms ? (unsigned)(std::ceil(ms / 15.625) * 15.625) + 2 : 0; }

// Average frame time over frames 20..320 with `workMs` of work per frame.
static double averageFrame(int fps, unsigned workMs) {
	FrameLimiter limiter(fps);
	unsigned now = 1000, start = 0;
	for (int frame = 0; frame < 320; ++frame) {
		if (frame == 20) start = now;
		now += workMs;
		now += coarseSleep(limiter.sleepMs(now));
	}
	return (now - start) / 300.0;
}

int main() {
	expectNear(averageFrame(30, 22), 1000.0 / 30, 0.5, "30 fps limit, 22 ms of work: 33.3 ms per frame on average");
	expectNear(averageFrame(30, 5), 1000.0 / 30, 0.5, "30 fps limit, 5 ms of work: 33.3 ms per frame on average");
	expectNear(averageFrame(30, 50), 50.0, 0.01, "30 fps limit, 50 ms of work: no sleeping");
	expectNear(averageFrame(0, 22), 22.0, 0.01, "limit 0: no sleeping");
	{
		// A long frame (level loading) does not make the next frames run fast to catch up.
		FrameLimiter limiter(30);
		unsigned now = 0;
		for (int i = 0; i < 10; ++i) { now += 10; now += limiter.sleepMs(now); }
		now += 500;
		const unsigned afterStall = limiter.sleepMs(now);
		expectNear(afterStall, 0, 0, "after a 500 ms frame: no sleep");
		now += 10;
		expectNear(limiter.sleepMs(now), 23, 1, "next frame after the stall is paced from the stall");
	}
	printf("%d failures\n", failures);
	return failures ? 1 : 0;
}
