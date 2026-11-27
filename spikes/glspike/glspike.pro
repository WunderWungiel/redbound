# Throwaway device spike for the Symbian port (plan Task 0). Deleted in Task 11.
# QGLWidget + GLES2, touch, keys, QAudioOutput, QMediaPlayer, QAccelerometer, haptics.
# In-source build only (Qt 4.7 + sbsv2): run build.bat from this folder's parent or anywhere.

TEMPLATE = app
TARGET = glspike
QT += opengl
CONFIG += mobility
MOBILITY += sensors feedback multimedia

# Lower than the real app's 1.2.0, so installing Redbound later replaces the spike.
VERSION = 0.1.0

symbian {
    TARGET.UID3 = 0xE5B0D3A1
    TARGET.EPOCSTACKSIZE = 0x14000
    TARGET.EPOCHEAPSIZE = 0x100000 0x4000000
    MMP_RULES += ALWAYS_BUILD_AS_ARM
    LIBS += -llibGLESv2 \
        -llibEGL
}

SOURCES += main.cpp
