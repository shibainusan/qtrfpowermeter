QT += testlib network
QT -= gui

CONFIG += console testcase c++17
CONFIG -= app_bundle

TARGET = tst_scpi_server

INCLUDEPATH += ../../src

SOURCES += \
    test_scpi_server.cpp \
    ../../src/scpiserver.cpp

HEADERS += \
    ../../src/scpiserver.h
