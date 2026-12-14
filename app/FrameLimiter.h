#pragma once

namespace redbound {

// graphics.fps_limit pacing. Frames are scheduled 1000/fps ms apart, and the
// sleep asked for is measured against that schedule, not against the previous
// frame, so a sleep that wakes up late (usleep on Symbian rounds up to the
// system tick) is made up on the next frame. A frame that ends more than one
// period behind the schedule restarts it, so a stall is not followed by a
// burst of unpaced frames.
class FrameLimiter {
public:
	explicit FrameLimiter(int fps);
	// Changes the pacing and restarts the schedule.
	void setLimit(int fps);
	// Call once per frame when its work is done; returns how long to sleep.
	unsigned sleepMs(unsigned nowMs);

private:
	double m_period;
	double m_last;
	bool m_started;
};

}
