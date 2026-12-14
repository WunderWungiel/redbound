# Throwaway device spike for the port menu (plan 2026-12-14, Task 0). Deleted in Task 7.
# A Qt Quick Components view over a QGLWidget holding ~24 MB of textures.
# In-source build only (Qt 4.7 + sbsv2): use build.bat (build.bat raster for the raster build).

TEMPLATE = app
TARGET = menuspike
QT += opengl declarative

# Lower than the real app's version; its own UID, so it doesn't replace Redbound.
VERSION = 0.1.0

symbian {
    TARGET.UID3 = 0xE5B0D3A2
    TARGET.EPOCSTACKSIZE = 0x14000
    TARGET.EPOCHEAPSIZE = 0x100000 0x4000000
    MMP_RULES += ALWAYS_BUILD_AS_ARM
    CONFIG += qt-components
    LIBS += -llibGLESv2 \
        -llibEGL \
        -lcone \
        -lws32 \
        -lavkon \
        -leikcore
}

SOURCES += main.cpp
RESOURCES += menuspike.qrc
