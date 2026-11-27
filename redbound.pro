# Redbound for Symbian^3/Anna/Belle (Qt 4.7.4, GCCE), Harmattan later.
# In-source build only (Qt 4.7 + sbsv2): use build_symbian.bat.
# Task 2 state: KA3D plus a stub main; the game sources arrive in Tasks 3-5.

TEMPLATE = app
TARGET = redbound
VERSION = 1.2.0

symbian {
    TARGET.UID3 = 0xE5B0D3A1
    TARGET.EPOCSTACKSIZE = 0x14000
    TARGET.EPOCHEAPSIZE = 0x100000 0x4000000
    MMP_RULES += ALWAYS_BUILD_AS_ARM
}

include(ka3d.pri)

SOURCES += platforms/symbian/stub_main.cpp
