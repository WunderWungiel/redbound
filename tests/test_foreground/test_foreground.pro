# Foreground: whether the game window is in front (Qt activation, Avkon
# foreground, window visibility, the menu's task switcher button).
include(../common.pri)
TARGET = test_foreground
INCLUDEPATH += ../../port/platform
SOURCES += test_foreground.cpp \
    ../../port/platform/Foreground.cpp
