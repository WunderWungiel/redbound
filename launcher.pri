# The launcher: data paths, .deb import, SHA-256, arcade records, zlib.
include($$PWD/zlib.pri)

INCLUDEPATH += $$PWD/port/launcher

HEADERS += \
    $$PWD/port/launcher/DebImport.h \
    $$PWD/port/launcher/Paths.h \
    $$PWD/port/launcher/Records.h \
    $$PWD/port/launcher/Sha256.h

SOURCES += \
    $$PWD/port/launcher/DebImport.cpp \
    $$PWD/port/launcher/Paths.cpp \
    $$PWD/port/launcher/Records.cpp \
    $$PWD/port/launcher/Sha256.cpp
