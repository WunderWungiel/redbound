# I18nModel: translated text with English fallback, %s/%d formatting, the
# language list and switching languages through Config.
include(../common.pri)
QT += core
CONFIG += qt
TARGET = test_i18n_model
DEFINES += REDBOUND_LANG_DIR=\\\"$$PWD/../../assets/lang\\\"
INCLUDEPATH += ../../port/menu \
    ../../port/overlay \
    ../../port/launcher
HEADERS += ../../port/menu/I18nModel.h \
    ../../port/overlay/I18n.h \
    ../../port/overlay/Config.h \
    ../../port/menu/SettingKeys.h \
    ../../port/launcher/Paths.h
SOURCES += test_i18n_model.cpp \
    ../../port/menu/I18nModel.cpp \
    ../../port/overlay/I18n.cpp \
    ../../port/overlay/Config.cpp \
    ../../port/menu/SettingKeys.cpp \
    ../../port/launcher/Paths.cpp
