# Redbound for Symbian^3/Anna/Belle (Qt 4.7.4, GCCE), Harmattan later.
# In-source build only (Qt 4.7 + sbsv2): use build_symbian.bat.

TEMPLATE = app
TARGET = redbound
VERSION = 1.2.0
# The one place the version is written: the code (port/Version.h) and
# build_symbian.bat (the .sis name) read it from here.
DEFINES += REDBOUND_VERSION=$$VERSION
QT += opengl declarative
CONFIG += mobility
MOBILITY += sensors \
    feedback \
    multimedia
symbian:CONFIG += qt-components

symbian {
    TARGET.UID3 = 0xE5B0D3A1
    TARGET.EPOCSTACKSIZE = 0x14000
    TARGET.EPOCHEAPSIZE = 0x100000 0x4000000
    MMP_RULES += ALWAYS_BUILD_AS_ARM
    ICON = platforms/symbian/icon.svg
    DEPLOYMENT.display_name = Redbound
    # apgrfx/apparc/cone/ws32: TApaTask::SendToBackground (task switcher button).
    LIBS += -lhal \
        -leuser \
        -lapgrfx \
        -lapparc \
        -lcone \
        -lws32
    vendorinfo = "%{\"Redbound\"}" ":\"Redbound\""
    redbound_vendor.pkg_prerules = vendorinfo
    DEPLOYMENT += redbound_vendor
    # Strings look in <private dir>/assets/lang/ (I18n.cpp); the import
    # screen needs them before any game data exists.
    redbound_lang.sources = assets/lang/languages \
        assets/lang/en.lang \
        assets/lang/es.lang \
        assets/lang/fr.lang \
        assets/lang/it.lang \
        assets/lang/pt.lang
    redbound_lang.path = !:/private/E5B0D3A1/assets/lang
    DEPLOYMENT += redbound_lang
    # The gear on the pause screen (PortMenuButton.cpp).
    redbound_ui.sources = assets/ui/settings.png
    redbound_ui.path = !:/private/E5B0D3A1/assets/ui
    DEPLOYMENT += redbound_ui
}

include(redbound_core.pri)

RESOURCES += qml.qrc

INCLUDEPATH += $$PWD/app \
    $$PWD/port/audio \
    $$PWD/port/menu \
    $$PWD/port/platform

HEADERS += \
    $$PWD/port/menu/ConfigModel.h \
    $$PWD/port/menu/I18nModel.h \
    $$PWD/port/menu/PortMenuApi.h \
    $$PWD/port/menu/PortMenuHost.h \
    $$PWD/port/menu/ImportModel.h \
    $$PWD/port/platform/Input.h \
    $$PWD/port/platform/Platform.h \
    $$PWD/port/platform/Foreground.h \
    $$PWD/port/platform/GameApplication.h \
    $$PWD/port/platform/GameWidget.h \
    $$PWD/port/platform/ImportWorker.h \
    $$PWD/port/audio/Audio.h \
    $$PWD/port/audio/MixerDevice.h \
    $$PWD/app/AmbientSounds.h \
    $$PWD/app/AppContext.h \
    $$PWD/app/FadeOverlay.h \
    $$PWD/app/FileUtils.h \
    $$PWD/app/FrameLimiter.h \
    $$PWD/app/Hud.h \
    $$PWD/app/LaunchOptions.h \
    $$PWD/app/LevelMenu.h \
    $$PWD/app/LevelSession.h \
    $$PWD/app/Log.h \
    $$PWD/app/PlayerInput.h \
    $$PWD/app/PortMenuButton.h \
    $$PWD/app/SceneSetup.h \
    $$PWD/app/SceneTarget.h \
    $$PWD/app/SkyRenderer.h

SOURCES += \
    $$PWD/port/menu/ConfigModel.cpp \
    $$PWD/port/menu/I18nModel.cpp \
    $$PWD/port/menu/PortMenuApi.cpp \
    $$PWD/port/menu/PortMenuHost.cpp \
    $$PWD/port/menu/ImportModel.cpp \
    $$PWD/port/platform/Platform.cpp \
    $$PWD/port/platform/Foreground.cpp \
    $$PWD/port/platform/GameApplication.cpp \
    $$PWD/port/platform/GameWidget.cpp \
    $$PWD/port/platform/ImportWorker.cpp \
    $$PWD/port/audio/Audio.cpp \
    $$PWD/port/audio/MixerDevice.cpp \
    $$PWD/app/AmbientSounds.cpp \
    $$PWD/app/FadeOverlay.cpp \
    $$PWD/app/FileUtils.cpp \
    $$PWD/app/FrameLimiter.cpp \
    $$PWD/app/Hud.cpp \
    $$PWD/app/LaunchOptions.cpp \
    $$PWD/app/LevelMenu.cpp \
    $$PWD/app/LevelSession.cpp \
    $$PWD/app/Log.cpp \
    $$PWD/app/PlayerInput.cpp \
    $$PWD/app/PortMenuButton.cpp \
    $$PWD/app/SceneSetup.cpp \
    $$PWD/app/SceneTarget.cpp \
    $$PWD/app/SkyRenderer.cpp \
    $$PWD/app/main.cpp
