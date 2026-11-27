#pragma once
// Test controls for tests/support/FakePlatform.cpp, a desktop stand-in for
// port/platform/Platform.cpp with no Qt: keys, clock and tilt are set by the test.
#include "../../port/platform/Input.h"

namespace redbound {
namespace fake {

void setTicks(unsigned int ms);
void advanceTicks(unsigned int ms);
void setKey(Key k, bool down);
void releaseAllKeys();
// Accelerometer reading in m/s^2; readTilt returns false until one is set.
void setTilt(float x, float y, float z);
void clearTilt();

}
}
