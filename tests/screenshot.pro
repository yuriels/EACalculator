QT += core gui widgets svg

TEMPLATE = app
TARGET = screenshot
CONFIG += c++17 console warn_on
CONFIG -= app_bundle

INCLUDEPATH += ../core ../src ../src/widgets

SOURCES += \
    screenshot.cpp \
    ../core/cal.cpp \
    ../src/mainwindow.cpp \
    ../src/singlepage.cpp \
    ../src/batchpage.cpp \
    ../src/addedialog.cpp \
    ../src/batchmodel.cpp \
    ../src/delegates.cpp \
    ../src/widgets/sunchart.cpp \
    ../src/widgets/compasswidget.cpp

HEADERS += \
    ../core/cal.h \
    ../src/theme.h \
    ../src/mainwindow.h \
    ../src/singlepage.h \
    ../src/batchpage.h \
    ../src/addedialog.h \
    ../src/batchmodel.h \
    ../src/delegates.h \
    ../src/widgets/sunchart.h \
    ../src/widgets/compasswidget.h

RESOURCES += ../resources/icon.qrc
