################################################################################
### Choose between common configurations                                       #
################################################################################

macx:!contains(QT_CONFIG, static):contains(QMAKE_LIBS_OPENGL, AGL) {
  # Older shared Qt kits list AGL in both the mkspec and framework .prl files.
  # The macOS 26 SDK provides OpenGL without the legacy Carbon framework.
  QMAKE_LIBS_OPENGL = -framework OpenGL
  QMAKE_LIBS_OPENGL_QT = $$QMAKE_LIBS_OPENGL
  CONFIG -= link_prl
  equals(QMAKE_APPLE_DEVICE_ARCHS, arm64): QMAKE_CXXFLAGS += -include arm_acle.h
}

unix:isEmpty(PRESET) {                     # command-line argument to override
  ### Link dynamically against system-wide installed libraries(default).
  if(!macx) {
    PRESET = linux_all_dynamic
    ### Link statically against all.
    #PRESET = linux_static
    ### Link statically as much as possible.except Qt.
    #PRESET = linux_all_static
  } else {
    PRESET = osx_dist
  }
}

win32:isEmpty(PRESET) {
  PRESET = win32
}

!contains(PRESET, linux_all_static) {                 # Linux Desktop integration
  unix:INSTALLS   += desktop_entry mime_package mime_link icons
}

unix {                                                       # Linux / MacOS X
  contains(PRESET, linux_all_static) {
    ### When installing into a self-contained directory structure use relative
    ### paths at runtime in order to support relocation.
    isEmpty(INSTALLBASE): INSTALLBASE = .
    target.path           = "$$INSTALLBASE"
    documentation.path    = "$$INSTALLBASE/doc"
    manual.path           = "$$INSTALLBASE/manual"
    translationfiles.path = "$$INSTALLBASE/translations"
    plugins.path          = "$$INSTALLBASE/plugins"
  } else {
    ### this is what is called "prefix" when using GNU autotools
    isEmpty(INSTALLBASE): INSTALLBASE = /usr
    target.path           = "$$INSTALLBASE/bin"
    documentation.path    = "$$INSTALLBASE/share/doc/alphaplot"
    manual.path = "$$INSTALLBASE/share/doc/alphaplot/manual"
    translationfiles.path = "$$INSTALLBASE/share/alphaplot/translations"
    plugins.path      = "$$INSTALLBASE/lib/alphaplot/plugins"
  }
}                                                            # Linux / MacOS X

win32 {                                                      # Windows
  isEmpty(INSTALLBASE): INSTALLBASE = .
  target.path            = "$$INSTALLBASE"
  documentation.path     = "$$INSTALLBASE"
  translationfiles.path  = "$$INSTALLBASE/translations"
  plugins.path           = "$$INSTALLBASE/fitPlugins"
}

### 64bit Linux only suffix
#linux-g++-64: libsuff  = 64
#unix:LIBS             += -L/usr/lib$${libsuff}

################################################################################
### Optional features                                                          #
################################################################################

### a console displaying output of scripts.
DEFINES         += SCRIPTING_CONSOLE
DEFINES         += SCRIPTING_MUPARSER
### a dialog for selecting the scripting language.
DEFINES         += SCRIPTING_DIALOG
DEFINES         += SEARCH_FOR_UPDATES

!contains(PRESET, linux_all_dynamic) {
  DEFINES       += DYNAMIC_PLUGIN_PATH
}

################################################################################
### Dependencies                                                               #
################################################################################

contains(PRESET, linux_all_dynamic) {
  ### dynamically link against installed system-wide
  message(Build configuration: Linux all dynamic)

  LIBS         += -lgsl -lgslcblas
}

contains(PRESET, linux_static) {
  ### Link statically and dynamically against rest.
  LIBS         += -lgsl -lgslcblas
}

contains(PRESET, linux_all_static) {
  ### mostly static linking, for self-contained binaries
  message(Build configuration: Linux all static)

  LIBS         += /usr/lib/libgsl.a /usr/lib/libgslcblas.a
}

contains(PRESET, osx_dist) {
  message(Build configuration: macOS)
  GSL_ROOT_PATH = $$clean_path($$(GSL_ROOT))
  isEmpty(GSL_ROOT_PATH): GSL_ROOT_PATH = $$system(brew --prefix gsl)
  !isEmpty(GSL_ROOT_PATH) {
    INCLUDEPATH += "$${GSL_ROOT_PATH}/include"
    LIBS += "-L$${GSL_ROOT_PATH}/lib"
  }
  LIBS += -lgsl -lgslcblas
}

win32:!mxe {
  message(Build configuration: Windows)
  GSL_ROOT_PATH = $$clean_path($$(GSL_ROOT))
  isEmpty(GSL_ROOT_PATH): error(Set GSL_ROOT to a GSL installation built for the target compiler and architecture.)
  INCLUDEPATH += "$${GSL_ROOT_PATH}/include"
  msvc {
    # Generate explicit compile rules for shadow builds with nmake and jom.
    CONFIG += no_batch
    LIBS += "-L$${GSL_ROOT_PATH}/lib" gsl.lib gslcblas.lib
    QMAKE_CXXFLAGS += /utf-8
  } else {
    LIBS += "-L$${GSL_ROOT_PATH}/lib" -lgsl -lgslcblas
  }
  LIBS += -lopengl32
}

mxe {
  ### Mingw cross compilation environment on Linux.
  message(Build configuration: Mxe all static)

  QMAKE_CXXFLAGS +=-g
  DEFINES        += CONSOLE
    
  LIBS           +=  -mwindows -lgsl -lgslcblas

  # Qt libs specified here to get around a dependency bug in qmake
  LIBS += -lQt6OpenGL -lQt6Gui -lQt6Widgets -lQt6Network -lQt6Core -lQt6Svg
  LIBS += -lQt6PrintSupport -lQt6Xml -lQt6DataVisualization
  LIBS += -lole32 -loleaut32 -limm32 -lcomdlg32 -luuid 
  LIBS += -lwinspool -lssl -lcrypto -lwinmm -lgdi32 -lws2_32
  LIBS += -ljpeg -lpng -lmng -ltiff -llzma -llcms2
  LIBS += -lopengl32 -lglu32 
}
