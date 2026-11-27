# Vendored zlib 1.3.1 (third_party/zlib, unmodified). Only the in-memory
# inflate/deflate parts are built; the gz* file API is not used.
# Include it as "../../third_party/zlib/zlib.h" (relative), so the Symbian
# SDK's own epoc32/include/stdapis/zlib.h never shadows it.
INCLUDEPATH += $$PWD/third_party/zlib

SOURCES += \
    $$PWD/third_party/zlib/adler32.c \
    $$PWD/third_party/zlib/compress.c \
    $$PWD/third_party/zlib/crc32.c \
    $$PWD/third_party/zlib/deflate.c \
    $$PWD/third_party/zlib/infback.c \
    $$PWD/third_party/zlib/inffast.c \
    $$PWD/third_party/zlib/inflate.c \
    $$PWD/third_party/zlib/inftrees.c \
    $$PWD/third_party/zlib/trees.c \
    $$PWD/third_party/zlib/uncompr.c \
    $$PWD/third_party/zlib/zutil.c
