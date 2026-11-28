# FrameLimiter: graphics.fps_limit pacing with a coarse sleep.
include(../common.pri)
TARGET = test_frame_limiter
INCLUDEPATH += ../../app
SOURCES += test_frame_limiter.cpp \
    ../../app/FrameLimiter.cpp
