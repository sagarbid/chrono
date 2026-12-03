QT += core gui qml quick quickcontrols2 dbus network

CONFIG += c++17 release
TARGET = chrono
TEMPLATE = app

# The binary goes in a subdirectory: a file named build/chrono would shadow the
# standard <chrono> header, since qmake puts the build directory on the include path.
DESTDIR = bin

HEADERS += \
    src/backend.h \
    src/theme.h \
    src/translator.h \
    src/weather.h \
    src/zones.h \
    src/timers.h \
    src/agenda.h

SOURCES += \
    src/main.cpp \
    src/backend.cpp \
    src/theme.cpp \
    src/translator.cpp \
    src/weather.cpp \
    src/zones.cpp \
    src/timers.cpp \
    src/agenda.cpp

RESOURCES += src/resources.qrc
