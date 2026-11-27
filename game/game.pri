# The game core (pure C++03, no Qt). Included by the tests and by the app.
INCLUDEPATH += $$PWD/include
HEADERS += \
    $$PWD/include/redbound/Action.h \
    $$PWD/include/redbound/Physics.h \
    $$PWD/include/redbound/Rail.h \
    $$PWD/include/redbound/Trigger.h \
    $$PWD/include/redbound/World.h
SOURCES += \
    $$PWD/src/Actions.cpp \
    $$PWD/src/Physics.cpp \
    $$PWD/src/Rail.cpp \
    $$PWD/src/Trigger.cpp
