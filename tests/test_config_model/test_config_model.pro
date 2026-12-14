# ConfigModel: the setting keys table defaults, validation, clamping and
# change tracking exposed to QML.
include(../common.pri)
QT += core
CONFIG += qt
TARGET = test_config_model
INCLUDEPATH += ../../port/menu \
    ../../port/overlay \
    ../../port/launcher
HEADERS += ../../port/menu/SettingKeys.h \
    ../../port/menu/ConfigModel.h \
    ../../port/overlay/Config.h \
    ../../port/launcher/Paths.h
SOURCES += test_config_model.cpp \
    ../../port/menu/SettingKeys.cpp \
    ../../port/menu/ConfigModel.cpp \
    ../../port/overlay/Config.cpp \
    ../../port/launcher/Paths.cpp
