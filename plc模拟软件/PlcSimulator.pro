QT += core widgets network

CONFIG += c++17

TARGET = PlcSimulator
TEMPLATE = app

# 源文件
SOURCES += \
    main.cpp \
    mainwindow.cpp \
    tcpserver.cpp

# 头文件
HEADERS += \
    mainwindow.h \
    tcpserver.h

# UI文件
FORMS += \
    mainwindow.ui

# 输出目录
DESTDIR = bin
OBJECTS_DIR = build
MOC_DIR = build
RCC_DIR = build
UI_DIR = build

