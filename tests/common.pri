# Shared settings for the desktop test harness (Qt 4.8.1 MinGW, g++ 4.4).
# Plain C++03 console programs: no Qt libraries are linked.
TEMPLATE = app
QT -= gui core
CONFIG += console release
CONFIG -= qt app_bundle
QMAKE_CXXFLAGS += -std=gnu++98 -Wall -Wextra
