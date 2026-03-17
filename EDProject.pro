QT += core widgets network sql

CONFIG += c++17

TARGET = EDProject
TEMPLATE = app

# 源文件
SOURCES += \
    main.cpp \
    mainwindow.cpp \
    agtslottabledelegate.cpp \
    connectiondisconnectlog.cpp \
    datamodel.cpp \
    ed2linewidget.cpp \
    logger.cpp \
    modelmanager.cpp \
    tcpclient.cpp \
    tcpworkerthread.cpp \
    database.cpp \
    positioneditdialog.cpp \
    multiheader.cpp

# 头文件
HEADERS += \
    mainwindow.h \
    agtslottabledelegate.h \
    connectiondisconnectlog.h \
    datamodel.h \
    ed2linewidget.h \
    logger.h \
    modelmanager.h \
    tcpclient.h \
    tcpworkerthread.h \
    database.h \
    positioneditdialog.h \
    multiheader.h

# UI文件
FORMS += \
    mainwindow.ui

# 输出目录
DESTDIR = bin
OBJECTS_DIR = build
MOC_DIR = build
RCC_DIR = build
UI_DIR = build

RESOURCES += \
    img.qrc

DISTFILES +=