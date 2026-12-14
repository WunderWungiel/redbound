# PlayerInput (app/) linked against tests/support/FakePlatform instead of the
# Qt platform layer, with the real Config.
include(../common.pri)
TARGET = test_player_input
INCLUDEPATH += ../../port/overlay \
    ../../port/launcher
HEADERS += ../../app/PlayerInput.h \
    ../../port/platform/Input.h \
    ../../port/platform/Platform.h \
    ../support/FakePlatform.h \
    ../../port/overlay/Config.h \
    ../../port/menu/SettingKeys.h \
    ../../port/launcher/Paths.h
SOURCES += test_player_input.cpp \
    ../support/FakePlatform.cpp \
    ../../app/PlayerInput.cpp \
    ../../port/overlay/Config.cpp \
    ../../port/menu/SettingKeys.cpp \
    ../../port/launcher/Paths.cpp
