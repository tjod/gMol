#CC = /opt/local/bin/gcc
#FC = /opt/local/bin/gfortran

QMAKE_CXXFLAGS += -DCHEM  -DPDBREADER
QMAKE_CXXFLAGS_DEBUG += -DDEBUG
#QMAKE_CXXFLAGS_RELEASE
QT += opengl \
    network \
    sql \
    widgets \
    webkit \
    webkitwidgets \
    uitools
QTPLUGIN += qsqlite
CONFIG += glu
    #debug
HEADERS = glwidget.h \
    controls.h \
    web.h \
    gdial.h \
    chem.h \
    db.h \
    atom_properties.h \
    gramps.h \
    gmol.h \
    cpk.xpm \
    mainwindow.h \
    gmolApp.h \
    atom_values.h \
    fileDownload.h
SOURCES = glwidget.cpp \
    controls.cpp \
    web.cpp \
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
   INCLUDEPATH += /usr/local/include # use with Qt5.15
   LIBS += $$PWD/../gramps/qtgramps.a \
    -L/opt/homebrew/lib -lftgl \
    -L/opt/local/lib/gcc15 -lgfortran \
    -framework OPENGL # -framework GLUT

   QMAKE_LFLAGS += -Wl,-rpath,@executable_path/../Frameworks
   //QMAKE_RPATHDIR += /Users/tj/Qt/5.15.2/clang_64/lib/
   QMAKE_RPATHDIR += /opt/local/lib/
   QMAKE_RPATHDIR += /opt/local/lib/gcc15 # for libgfortran
   QMAKE_RPATHDIR += /usr/local/lib/

   QMAKE_INFO_PLIST = $$PWD/Info.plist
   ICON = gmol.icns
   QMAKE_CXXFLAGS += -D__APPLE__
   QMAKE_MACOSX_DEPLOYMENT_TARGET = 15.6
   QMAKE_CXXFLAGS += -Wno-gnu-inline-cpp-without-extern
}

# install
target.path = gmol
sources.files = gmol.pro
sources.path = gmol
INSTALLS += target \
    sources

OTHER_FILES += $$PWD/gmol.icns $$PWD/Info.plist

