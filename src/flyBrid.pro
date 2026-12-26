QT += core gui multimedia
greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = flyBrid
TEMPLATE = app

# Qt 6 要求 C++17；Qt 5.15 也支持。用 c++17 可同时兼容 Windows 上的 MinGW 与 MSVC。
CONFIG += c++17

# 源码是 UTF-8（含中文注释与界面文字）。MSVC 默认按本地代码页读源码，
# 不加 /utf-8 会出现中文乱码甚至编译错误；MinGW/GCC 默认就是 UTF-8，无需设置。
win32-msvc*: QMAKE_CXXFLAGS += /utf-8

DEFINES += QT_DEPRECATED_WARNINGS

SOURCES += \
    main.cpp \
    bird.cpp \
    game.cpp \
    uiwidgets.cpp \
    overlaypanel.cpp \
    settingspanel.cpp \
    recordspanel.cpp \
    aboutpanel.cpp

HEADERS += \
    bird.h \
    game.h \
    uiwidgets.h \
    overlaypanel.h \
    settingspanel.h \
    recordspanel.h \
    aboutpanel.h

RESOURCES += \
    qrc.qrc

# 刘一霖负责模块：小鸟 / 键鼠操作 / 界面切换
# 田浩铭负责模块：管道 / 碰撞 / 计分 / 难度 / 音效 / 最高分存档

include(modules/modules.pri)

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target