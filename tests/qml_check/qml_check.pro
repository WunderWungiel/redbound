# QML load check for the port menu (plan 2026-12-14, Task 2). Built with the
# Qt Simulator's Qt 4.7.4 MinGW, which ships com.nokia.symbian 1.1.
# Loads every QML file in qml.qrc, pushes every section page, and checks the
# static rules: every Page locks landscape, every i18n key is in en.lang.
TEMPLATE = app
TARGET = qml_check
QT += core gui declarative
CONFIG += console release
CONFIG -= app_bundle
QMAKE_CXXFLAGS += -std=gnu++98 -Wall -Wextra
DEFINES += REDBOUND_LANG_DIR=\\\"$$PWD/../../assets/lang\\\" \
    REDBOUND_SOURCE_DIR=\\\"$$PWD/../..\\\"
INCLUDEPATH += ../../port/menu \
    ../../port/overlay
HEADERS += ../../port/menu/SettingKeys.h \
    ../../port/menu/ConfigModel.h \
    ../../port/menu/I18nModel.h \
    ../../port/menu/PortMenuApi.h \
    ../../port/menu/ImportModel.h \
    ../../port/platform/ImportWorker.h \
    ../../port/overlay/Config.h \
    ../../port/overlay/I18n.h
SOURCES += qml_check.cpp \
    ../../port/menu/SettingKeys.cpp \
    ../../port/menu/ConfigModel.cpp \
    ../../port/menu/I18nModel.cpp \
    ../../port/menu/PortMenuApi.cpp \
    ../../port/menu/ImportModel.cpp \
    ../../port/platform/ImportWorker.cpp \
    ../../port/overlay/Config.cpp \
    ../../port/overlay/I18n.cpp
include(../../launcher.pri)
RESOURCES += ../../qml.qrc
