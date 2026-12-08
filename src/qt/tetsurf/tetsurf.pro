TARGET = dbsurf

TEMPLATE += app
CONFIG += console
QT += sql core widgets
macx {
  CONFIG -= app_bundle
  QMAKE_MAC_SDK = macosx
  #QMAKE_MACOSX_DEPLOYMENT_TARGET = 12.7
  QMAKE_CXXFLAGS += -stdlib=libc++
}
INCLUDEPATH  += ../ ../ChemDb
HEADERS += \
    types.h \
    ../db.h \
    ../ChemDb/dbchem.h \
    ../atom_properties.h \
    ../atom_values.h

SOURCES += main.cpp \
   ../db.cpp \
   ../ChemDb/dbchem.cpp
