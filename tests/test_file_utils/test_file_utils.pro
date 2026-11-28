# FileUtils path helpers (pure string functions).
include(../common.pri)
TARGET = test_file_utils
INCLUDEPATH += ../../app
SOURCES += test_file_utils.cpp \
    ../../app/FileUtils.cpp
