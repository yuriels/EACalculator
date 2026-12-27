QT += core gui widgets svg
# Qt 6 中 widgets 已包含在 core gui 之外，无需额外处理；Qt 5 需显式加入 widgets
greaterThan(QT_MAJOR_VERSION, 5): QT += widgets

TEMPLATE = app
TARGET = EACalculator
CONFIG += c++17 warn_on

# 源文件统一使用 UTF-8 编码（MSVC 需要 /utf-8，MinGW 默认即为 UTF-8）
msvc: QMAKE_CXXFLAGS += /utf-8

RC_ICONS = resources/EA-Calculator.ico

INCLUDEPATH += core src src/widgets

SOURCES += \
    core/cal.cpp \
    src/main.cpp \
    src/mainwindow.cpp \
    src/singlepage.cpp \
    src/batchpage.cpp \
    src/addedialog.cpp \
    src/batchmodel.cpp \
    src/delegates.cpp \
    src/widgets/sunchart.cpp \
    src/widgets/compasswidget.cpp

HEADERS += \
    core/cal.h \
    src/theme.h \
    src/mainwindow.h \
    src/singlepage.h \
    src/batchpage.h \
    src/addedialog.h \
    src/batchmodel.h \
    src/delegates.h \
    src/widgets/sunchart.h \
    src/widgets/compasswidget.h

RESOURCES += \
    resources/icon.qrc

DISTFILES += \
    resources/style.qss \
    resources/EA-Calculator.ico \
    resources/EACulator.png
