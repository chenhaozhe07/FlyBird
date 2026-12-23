#-------------------------------------------------
# selftest.pro —— 无界面自测程序（李泽轩可直接用来做回归）
#
# 构建与运行：
#     mkdir -p build-selftest && cd build-selftest
#     qmake ../tests/selftest.pro && make
#     ./selftest
# 返回码 0 表示全部通过。
#-------------------------------------------------

QT += core gui
greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = selftest
TEMPLATE = app
CONFIG += console c++17

# MSVC 下源码为 UTF-8，需显式告知编译器（否则中文注释/断言名乱码）
win32-msvc*: QMAKE_CXXFLAGS += /utf-8
CONFIG -= app_bundle

# 复用被测模块（含 INCLUDEPATH 与 multimedia）
include(../modules/modules.pri)

SOURCES += selftest.cpp