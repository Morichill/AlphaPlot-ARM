QMAKE_PROJECT_DEPTH = 0

include(../../config.pri)
TARGET            = fitRational0
TEMPLATE          = lib

CONFIG           += thread
CONFIG           += warn_on 
CONFIG           += release
CONFIG           += dll 

DESTDIR           = ../

INSTALLS += target
target.path = $$plugins.path
unix:contains(CONFIG, flatpak): target.path = /app/lib/AlphaPlot/plugins

SOURCES += fitRational0.cpp
