QT += core gui testlib
CONFIG += c++17 testcase
TARGET = pairs-game_tests
TEMPLATE = app

INCLUDEPATH += ../src

HEADERS += ../src/game.h ../src/theme.h ../src/translator.h
SOURCES += pairs-game_tests.cpp ../src/game.cpp ../src/theme.cpp ../src/translator.cpp
