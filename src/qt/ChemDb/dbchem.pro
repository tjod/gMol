CC = /opt/local/bin/gcc

#QMAKE_CXXFLAGS     += -DOBCHEM -DDEBUG
QMAKE_CXXFLAGS     += -DOBCHEM -DDEBUG -DPDBREADER
QT += sql \
    opengl \
    network

QMAKE_CXXFLAGS += -DQT5
unix:!macx {
 CONFIG += debug
 INCLUDEPATH  += /usr/include/openbabel-2.0 ../
 #INCLUDEPATH  += /Users/tj/Documents/openbabel/include/openbabel-2.0 ../
}
win32 {
CONFIG += console
 INCLUDEPATH  += /c/openbabel-2.3.2/build/install_dir/include/openbabel-2.0 ../
}
macx {
 BABEL=${HOME}/Documents/openbabel
 QMAKE_MACOSX_DEPLOYMENT_TARGET = 15.6
 CONFIG += glu #c++17
 #INCLUDEPATH  += /usr/local/include/openbabel3/ ../
 INCLUDEPATH  += $$BABEL/install/include/openbabel3 ../
 QMAKE_CXXFLAGS     += -D__APPLE__  -std=c++11
 #QMAKE_CXXFLAGS     += -mmacosx-version-min=12.1
 #QMAKE_CXXFLAGS     += -Wno-gnu-inline-cpp-without-extern -Wno-c++11-extensions
 CONFIG -= app_bundle
 QMAKE_MAC_SDK = macosx

#LIBS         += -L/usr/local/lib/ -lopenbabel
 LIBS          += -Wl,-force_load,$$BABEL/build/src/libopenbabel.a  $$BABEL/build/src/formats/libinchi/libinchi.a -lxml2 -lz
#LIBS         += -L${HOME}/Documents/openbabel/lib -l openbabel /opt/local/lib/libz.a
 QMAKE_RPATHDIR += /usr/local/lib/
}
unix:!macx {
 LIBS         += -L/usr/local/lib/ -lopenbabel
 #LIBS         += -L${HOME}/Documents/openbabel/lib/ -lopenbabel
}
win32 {
 LIBS         += -L"'c:/openbabel-2.3.2/build/install_dir/bin'" -lopenbabel
}
HEADERS       = dbchem.h \
                ../db.h \
                window.h
SOURCES       = main.cpp \
                window.cpp \
                ../db.cpp \
                dbchem.cpp

# install
target.path = dbchem
sources.files = dbchem.pro
sources.path = dbchem
INSTALLS += target sources
