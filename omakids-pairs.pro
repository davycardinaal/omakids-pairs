QT += core gui qml quick quickcontrols2

CONFIG += c++17 release
TARGET = omakids-pairs
TEMPLATE = app

HEADERS += \
    src/game.h \
    src/theme.h \
    src/translator.h

SOURCES += \
    src/main.cpp \
    src/game.cpp \
    src/theme.cpp \
    src/translator.cpp

RESOURCES += src/resources.qrc
