QMAKE_PROJECT_DEPTH = 0

include(../../config.pri)
TARGET = exp_saturation
TEMPLATE = lib
CONFIG += dll
CONFIG -= qt
CONFIG += release
DESTDIR = ../

INSTALLS += target
target.path = $$plugins.path
unix:contains(CONFIG, flatpak): target.path = /app/lib/AlphaPlot/plugins

SOURCES = exp_saturation.c
