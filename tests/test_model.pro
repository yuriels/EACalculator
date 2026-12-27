QT += core gui widgets svg

TEMPLATE = app
TARGET = test_model
CONFIG += c++17 console warn_on
CONFIG -= app_bundle

INCLUDEPATH += ../core ../src ../src/widgets

SOURCES += \
    test_model.cpp \
    ../core/cal.cpp \
    ../src/addedialog.cpp \
    ../src/batchmodel.cpp

HEADERS += \
    ../core/cal.h \
    ../src/addedialog.h \
    ../src/batchmodel.h
