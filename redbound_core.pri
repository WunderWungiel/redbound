# The port layer (C++03): scene world, ball controller, GLES2 renderer, 2D UI,
# config and languages, plus the game core, KA3D and the image loader.
# Included by redbound.pro. Platform, audio and launcher arrive in Tasks 4-5.
include($$PWD/game/game.pri)
include($$PWD/ka3d.pri)
include($$PWD/redbound_image.pri)

INCLUDEPATH += $$PWD/port/game \
    $$PWD/port/render/gles2 \
    $$PWD/port/ui \
    $$PWD/port/overlay \
    $$PWD/port/launcher \
    $$PWD/third_party/stb \
    $$PWD/third_party/dr_libs

HEADERS += \
    $$PWD/port/game/SceneWorld.h \
    $$PWD/port/game/BallController.h \
    $$PWD/port/render/gles2/GLES2.h \
    $$PWD/port/render/gles2/EffectParser.h \
    $$PWD/port/render/gles2/WaterReflection.h \
    $$PWD/port/ui/Ui.h \
    $$PWD/port/overlay/Config.h \
    $$PWD/port/overlay/I18n.h \
    $$PWD/port/launcher/Paths.h

SOURCES += \
    $$PWD/port/game/SceneWorld.cpp \
    $$PWD/port/game/BallController.cpp \
    $$PWD/port/render/gles2/GLES2.cpp \
    $$PWD/port/render/gles2/EffectParser.cpp \
    $$PWD/port/render/gles2/WaterReflection.cpp \
    $$PWD/port/ui/Ui.cpp \
    $$PWD/port/overlay/Config.cpp \
    $$PWD/port/overlay/I18n.cpp \
    $$PWD/port/launcher/Paths.cpp

symbian {
    LIBS += -llibGLESv2 \
        -llibEGL
}
