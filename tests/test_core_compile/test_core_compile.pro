# Compiles the port pieces that build without GLES2 (effect parser, image
# loader, config, languages, paths) as C++03, so C++11 creeping back in
# breaks the desktop harness. The GLES2 parts are only built by redbound.pro.
include(../common.pri)
include(../../redbound_image.pri)
TARGET = test_core_compile
INCLUDEPATH += ../../port/overlay \
    ../../port/launcher
HEADERS += ../../port/render/gles2/EffectParser.h \
    ../../port/overlay/Config.h \
    ../../port/menu/SettingKeys.h \
    ../../port/overlay/I18n.h \
    ../../port/launcher/Paths.h
SOURCES += test_core_compile.cpp \
    ../../port/render/gles2/EffectParser.cpp \
    ../../port/overlay/Config.cpp \
    ../../port/menu/SettingKeys.cpp \
    ../../port/overlay/I18n.cpp \
    ../../port/launcher/Paths.cpp
