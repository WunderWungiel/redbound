include(../common.pri)
include(../../launcher.pri)
TARGET = test_deb_import
HEADERS += ../support/MakeDeb.h
SOURCES += ../../port/launcher/tests/test_deb_import.cpp \
    ../support/MakeDeb.cpp
