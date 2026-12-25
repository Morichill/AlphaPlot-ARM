QMAKE_PROJECT_DEPTH = 0

include(../../config.pri)
TARGET = planck_wavelength
TEMPLATE = lib
CONFIG += dll
CONFIG -= qt
CONFIG += release
DESTDIR = ../

INSTALLS += target
target.path = $$plugins.path
unix:contains(CONFIG, flatpak): target.path = /app/lib/AlphaPlot/plugins

SOURCES = planck_wavelength.c

