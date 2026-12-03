QT += core gui quick quickcontrols2 testlib dbus network
CONFIG += c++17 testcase
TARGET = chrono_tests
TEMPLATE = app

INCLUDEPATH += ../src

HEADERS += ../src/backend.h ../src/theme.h ../src/translator.h ../src/weather.h ../src/zones.h ../src/timers.h ../src/agenda.h
SOURCES += chrono_tests.cpp ../src/backend.cpp ../src/theme.cpp ../src/translator.cpp ../src/weather.cpp ../src/zones.cpp ../src/timers.cpp ../src/agenda.cpp
