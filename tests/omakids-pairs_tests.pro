QT += core gui testlib
CONFIG += c++17 testcase
TARGET = omakids-pairs_tests
TEMPLATE = app

INCLUDEPATH += ../src

HEADERS += ../src/game.h ../src/theme.h ../src/translator.h
SOURCES += omakids-pairs_tests.cpp ../src/game.cpp ../src/theme.cpp ../src/translator.cpp
