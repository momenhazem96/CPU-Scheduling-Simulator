QT += core gui widgets
CONFIG += c++17

TARGET = OSScheduler
TEMPLATE = app

INCLUDEPATH += core gui

SOURCES += \
    core/scheduler.cpp \
    gui/main.cpp \
    gui/mainwindow.cpp \
    gui/ganttwidget.cpp

HEADERS += \
    core/process.h \
    core/scheduler.h \
    gui/mainwindow.h \
    gui/ganttwidget.h

# مع MSVC: الملفات UTF-8 (عشان الرموز والتعليقات العربي)
msvc: QMAKE_CXXFLAGS += /utf-8
