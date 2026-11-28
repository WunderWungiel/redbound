# Audio's mixer with REDBOUND_AUDIO_NO_DEVICE: no QAudioOutput or QMediaPlayer,
# mix() driven by the test on WAV clips the test writes.
include(../common.pri)
CONFIG += qt
QT = core
TARGET = test_audio_mix
DEFINES += REDBOUND_AUDIO_NO_DEVICE
INCLUDEPATH += ../../port/audio \
    ../../third_party/dr_libs
HEADERS += ../../port/audio/Audio.h
SOURCES += test_audio_mix.cpp \
    ../../port/audio/Audio.cpp
