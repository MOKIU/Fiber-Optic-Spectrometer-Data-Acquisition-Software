TEMPLATE	= app
HEADERS		= ../include/controlcenter.h \
    ../include/qcustomplot.h
FORMS		= controlcenter.ui
SOURCES		= controlcenter.cpp main.cpp fx2_download.cpp fx3_download.cpp streamer.cpp \
    qcustomplot.cpp
LIBS		+= -L../lib -lcyusb -lusb-1.0
QT		+= network
QT              += widgets printsupport
TARGET		= ../bin/cyusb_linux
INCLUDEPATH     = "/usr/include/qt4"
QMAKE_CXXFLAGS += -std=c++11
CONFIG += c++11
