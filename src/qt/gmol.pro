#CC = /opt/local/bin/gcc
#FC = /opt/local/bin/gfortran

QMAKE_CXXFLAGS += -DCHEM  -DPDBREADER
#QMAKE_CXXFLAGS_DEBUG += -DDEBUG
#QMAKE_CXXFLAGS_RELEASE
QMAKE_INFO_PLIST = Info.plist
QT += core gui widgets opengl openglwidgets network sql webenginewidgets
CONFIG += glu
    #debug
HEADERS = glwidget.h \
    controls.h \
    #web.h \
    gdial.h \
    chem.h \
    db.h \
    atom_properties.h \
    gramps.h \
    gmol.h \
    web.h \
    cpk.xpm \
    mainwindow.h \
    gmolApp.h \
    atom_values.h \
    fileDownload.h \
    ../gramps/bridge.h
SOURCES = glwidget.cpp \
    controls.cpp \
    #web.cpp \
    gramps.cpp \
    gmol.cpp \
    gdial.cpp \
    chem.cpp \
    chem_cartoon.cpp \
    chem_surface.cpp \
    chem_chain.cpp \
    ./ChemDb/dbchem.cpp \
    spline.cpp \
    mainwindow.cpp \
    web.cpp \
    main.cpp \
    gmolApp.cpp \
    db.cpp \
    fileDownload.cpp
FORMS += controls.ui

unix:!macx: {
    LIBS += ./qtgramps.so \
         -lGLU
}
win32 { 
    LIBS += -L./ \
        -lqtgramps \
        $$QMAKE_LIBS_OPENGL \
        -lgfortran
    
    # OBJECTS      +=  qtgramps.a
    CONFIG += console
    CONFIG -= debug
}
macx {
   INCLUDEPATH += /opt/local/include
   INCLUDEPATH += /usr/local/include
   LIBS += $$_PRO_FILE_PWD_/../gramps/qtgramps.a \
   -L/opt/homebrew/lib -lftgl \
   -L/opt/homebrew/lib/gcc/16 -lgfortran

   LIBS += -framework OPENGL # -framework GLUT
   LIBS += -F/usr/local/lib

   #QMAKE_LFLAGS += -Wl,-rpath,@executable_path/../Frameworks
   QMAKE_RPATHDIR += /opt/local/lib/
   QMAKE_RPATHDIR += /usr/local/lib/

   ICON = gmol.icns
   QMAKE_CXXFLAGS += -D__APPLE__
   #QMAKE_MAC_SDK = macosx13.1
   QMAKE_MACOSX_DEPLOYMENT_TARGET = 15.6
   QMAKE_CXXFLAGS += -Wno-gnu-inline-cpp-without-extern
}

# install
target.path = gmol
sources.files = gmol.pro
sources.path = gmol
INSTALLS += target \
    sources

OTHER_FILES += \
    Info.plist
    gmol.icns

RESOURCES +=

DISTFILES += \
    ../../lib/gmol.qss \
    gmol.qss
