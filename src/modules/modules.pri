# 用法：在 flyBrid.pro 的末尾加一行
#     include(modules/modules.pri)
# 然后 Qt Creator 里执行"构建 -> 执行 qmake"，右侧项目树就会出现这些文件。
#
# 注意：文件末尾的 `QT += multimedia` 若报 "Unknown module(s) in QT: multimedia"，
#       说明当前 Qt 未安装 Multimedia 模块，把那一行注释掉即可（静音但仍可编译）。

INCLUDEPATH += $$PWD

HEADERS += \
    $$PWD/stageconstants.h \
    $$PWD/difficulty.h \
    $$PWD/obstacle.h \
    $$PWD/pipepair.h \
    $$PWD/pipemanager.h \
    $$PWD/collisionresolver.h \
    $$PWD/scoremanager.h \
    $$PWD/savemanager.h \
    $$PWD/audiomanager.h

SOURCES += \
    $$PWD/difficulty.cpp \
    $$PWD/obstacle.cpp \
    $$PWD/pipepair.cpp \
    $$PWD/pipemanager.cpp \
    $$PWD/collisionresolver.cpp \
    $$PWD/scoremanager.cpp \
    $$PWD/savemanager.cpp \
    $$PWD/audiomanager.cpp

# --- 音效模块（可选依赖）-----------------------------------------------------
# QSoundEffect 属于 Qt Multimedia。Windows 的 Qt 安装不一定会装这个模块，
# 所以用 qtHaveModule() 先判断：装了就有声音，没装也能编译运行（静音降级）。
qtHaveModule(multimedia) {
    QT += multimedia
} else {
    message("FlyBird: 未找到 Qt Multimedia 模块，音效将自动降级为静音（游戏功能不受影响）")
}
