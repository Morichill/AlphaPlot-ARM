# Aspect framework legacy code
DEFINES += LEGACY_CODE_0_2_x
# Enable OpenGL for QCustomPlot
DEFINES += QCUSTOMPLOT_USE_OPENGL

# Qt modules
QT += core gui widgets opengl network svg
QT += printsupport datavisualization xml
qtHaveModule(openglwidgets): QT += openglwidgets

# Qt 6 specific modules
greaterThan(QT_MAJOR_VERSION, 5) | greaterThan(QT_VERSION_MAJOR, 5) {
    QT += core5compat qml
} else {
    QT += script scripttools
}

# enable C++17 runtime support
CONFIG += c++17
CONFIG += qt warn_on exceptions opengl thread

macx:!contains(QT_CONFIG, static):contains(QMAKE_LIBS_OPENGL, AGL) {
    # Older shared Qt kits list AGL in both the mkspec and framework .prl files.
    # The macOS 26 SDK provides OpenGL without the legacy Carbon framework.
    QMAKE_LIBS_OPENGL = -framework OpenGL
    QMAKE_LIBS_OPENGL_QT = $$QMAKE_LIBS_OPENGL
    CONFIG -= link_prl
    equals(QMAKE_APPLE_DEVICE_ARCHS, arm64): QMAKE_CXXFLAGS += -include arm_acle.h
}


INCLUDEPATH += alphaplot alphaplot/src ../data/translations

include(muparser.pri)
include(sourcefiles.pri)
INCLUDEPATH += $$PWD/../test
HEADERS += ../test/RegressionChecks.h
SOURCES += ../test/RegressionChecks.cpp
include(../config.pri)

#############################################################################
###################### BASIC PROJECT PROPERTIES #############################
#############################################################################

TARGET         = alphaplot
TEMPLATE       = app

DEFINES       += QT_PLUGIN
DEFINES       += TS_PATH="\\\"$$replace(translationfiles.path," ","\\ ")\\\""
DEFINES       += DOC_PATH="\\\"$$replace(documentation.path," ","\\ ")\\\""

!isEmpty(manual.path) {
  DEFINES     += MANUAL_PATH="\\\"$$replace(manual.path," ","\\ ")\\\""
}

!isEmpty(plugins.path) {
  DEFINES += PLUGIN_PATH=\\\"$$replace(plugins.path," ","\\ ")\\\"
}

!mxe {
  win32:DEFINES += QT_DLL QT_THREAD_SUPPORT
}

MOC_DIR         = ../tmp/alphaplot
OBJECTS_DIR     = ../tmp/alphaplot
DESTDIR         = ./

INSTALLS        += target

###################### STYLES ###############################################
RESOURCES      += ../data/styles/style.qrc

###################### ICONS ################################################
RESOURCES      += ../data/icons.qrc
RESOURCES      += ../data/xmlschema.qrc
RC_FILE         = ../data/alphaplot.rc
macx:ICON       = ../data/icons/app/alphaplot.icns

win32 {
  win_icon.files = ../data/icons/app/alphaplot.ico
  win_icon.path  = "$$INSTALLBASE"
  INSTALLS  += win_icon
}

###################### TRANSLATIONS #########################################
TRANSLATIONS = $$files($$PWD/../data/translations/alphaplot_*.ts)
CONFIG += embed_translations
QM_FILES_RESOURCE_PREFIX = /translations
load(lrelease)
# qmake cannot discover dependencies on generated QM files in a clean build.
rcc.depends += $$QM_FILES

###################### DOCUMENTATION ########################################
documentation.files += ../data/manual \
                       ../data/INSTALL.md \
                       ../data/alphaplot.css \
                       ../data/alphaplot-logo.png \
                       ../data/README.md \
                       ../data/CHANGES \
                       ../data/gpl-3.0.txt

INSTALLS        += documentation

unix {
  ###################### DESKTOP INTEGRATION ##################################

  #VARIABLES
  isEmpty(PREFIX) {
    PREFIX = /usr
  }

  desktop_entry.files = ../data/alphaplot.desktop
  desktop_entry.path  = "$$PREFIX/share/applications"

  mime_package.files  = ../data/alphaplot.xml
  mime_package.path   = "$$PREFIX/share/mime/packages"

  #deprecated
  mime_link.files     = ../data/x-aproj.desktop
  mime_link.path      = "$$PREFIX/share/mimelnk/application"

  contains(INSTALLS, icons) {
    # scalable icon
    icons.files       = ../data/icons/app/alphaplot.svg
    icons.path        = "$$PREFIX/share/icons/hicolor/scalable/apps"

    # hicolor icons for different resolutions
    resolutions       = 16 22 32 48 64 96 128
    for(res, resolutions) {
      eval(icon_hicolor_$${res}.files = ../data/icons/app/$${res}/alphaplot.png)
      eval(icon_hicolor_$${res}.path = "$$PREFIX/share/icons/hicolor/$${res}x$${res}/apps")
      INSTALLS                       += icon_hicolor_$${res}
    }

    # locolor icons for different resolutions
    resolutions        = 16 22 32 48 64 96 128
    for(res, resolutions) {
      eval(icon_locolor_$${res}.files = ../data/icons/app/$${res}/alphaplot.png)
      eval(icon_locolor_$${res}.path = "$$PREFIX/share/icons/locolor/$${res}x$${res}/apps")
      INSTALLS                       += icon_locolor_$${res}
    }
  }
}
