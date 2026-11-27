# KA3D engine (GPL v2), pinned commit plus third_party/ka3d-patches/*.patch.
# Set up with: bash scripts/setup-ka3d.sh
# Symbian (GCCE) and MinGW both take KA3D's POSIX/Linux code paths through
# REDBOUND_KA3D_POSIX (see patch 0002, include/lang/pp.h).
KA3D_DIR = $$PWD/third_party/ka3d
!exists($$KA3D_DIR/include/config/linux/config.h) {
    error("KA3D is not set up. Run: bash scripts/setup-ka3d.sh")
}

KA3D_SOURCES = $$files($$KA3D_DIR/source/lang/*.cpp) \
    $$files($$KA3D_DIR/source/io/*.cpp) \
    $$files($$KA3D_DIR/source/io/std/*.cpp) \
    $$files($$KA3D_DIR/source/math/*.cpp) \
    $$files($$KA3D_DIR/source/math/std/*.cpp) \
    $$files($$KA3D_DIR/source/gr/*.cpp) \
    $$files($$KA3D_DIR/source/hgr/*.cpp)
for(f, KA3D_SOURCES) {
    !contains(f, .*/test[.]cpp$) {
        SOURCES += $$f
    }
}

INCLUDEPATH += $$KA3D_DIR/include \
    $$KA3D_DIR/include/config/linux
DEFINES += REDBOUND_KA3D_POSIX
QMAKE_CXXFLAGS += -w -fpermissive
