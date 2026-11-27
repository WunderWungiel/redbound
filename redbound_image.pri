# Image loading (PVR/PNG/JPG via stb_image and the PVRTC decompressor).
SOURCES += $$PWD/port/render/gles2/ImageLoader.cpp \
    $$PWD/third_party/pvrtc/PVRTDecompress.cpp
INCLUDEPATH += $$PWD/port/render/gles2 \
    $$PWD/third_party/pvrtc \
    $$PWD/third_party/stb
