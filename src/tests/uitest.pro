#-------------------------------------------------
# uitest.pro —— 界面与交互的自动化回归
#
#     mkdir -p build-uitest && cd build-uitest
#     qmake ../tests/uitest.pro && make -j8
#     ./uitest                 # 只跑断言
#     ./uitest <截图目录>       # 顺便把各界面渲染成 PNG
#
# 返回码 0 = 全部通过。
#-------------------------------------------------

QT += core gui
greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = uitest
TEMPLATE = app
CONFIG += console c++17

# MSVC 下源码为 UTF-8，需显式告知编译器（否则中文注释/断言名乱码）
win32-msvc*: QMAKE_CXXFLAGS += /utf-8
CONFIG -= app_bundle

SRC = $$PWD/..

INCLUDEPATH += $$SRC

SOURCES += \
    uitest.cpp \
    $$SRC/game.cpp \
    $$SRC/bird.cpp \
    $$SRC/uiwidgets.cpp \
    $$SRC/overlaypanel.cpp \
    $$SRC/settingspanel.cpp \
    $$SRC/recordspanel.cpp \
    $$SRC/aboutpanel.cpp

HEADERS += \
    $$SRC/game.h \
    $$SRC/bird.h \
    $$SRC/uiwidgets.h \
    $$SRC/overlaypanel.h \
    $$SRC/settingspanel.h \
    $$SRC/recordspanel.h \
    $$SRC/aboutpanel.h

RESOURCES += $$SRC/qrc.qrc

# 被测模块（含 INCLUDEPATH 与 multimedia）
include($$SRC/modules/modules.pri)