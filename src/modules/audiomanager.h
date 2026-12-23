#ifndef FLYBIRD_AUDIOMANAGER_H
#define FLYBIRD_AUDIOMANAGER_H

#include <QObject>
#include <QString>

// ============================================================================
// AudioManager：短音效播放（SRS 7.2 音频接口 / 5.3 资源释放）
//
// 设计要点：
//   1. QSoundEffect 适合 <1s 的低延迟短音效（振翅/得分/碰撞），
//      不适合长背景音乐。
//   2. 资源缺失时必须"静默降级"而不是崩溃/报错框：最终的 wav 还没到位时，
//      组里其他人也要能正常编译运行（SRS 5.2 可靠性）。
//   3. 用 PIMPL 把 QSoundEffect 依赖藏在 .cpp 里，这样即使某个队友的 Qt
//      没装 Multimedia 模块，头文件依然能编译（.cpp 内有 __has_include 兜底）。
// ============================================================================

class AudioManager : public QObject
{
    Q_OBJECT

public:
    enum class Sfx {
        Flap,    // 振翅（SRS UC-003）
        Score,   // 得分（SRS 4.3.2）
        Hit      // 碰撞（SRS 4.3.1）
    };

    explicit AudioManager(QObject* parent = nullptr);
    ~AudioManager() override;

    void setEnabled(bool enabled);
    bool isEnabled() const;

    void setVolume(int percent);   // 0 ~ 100
    int  volume() const;

    void play(Sfx sfx);
    void stopAll();

private:
    struct Impl;
    Impl* d = nullptr;
};

#endif // FLYBIRD_AUDIOMANAGER_H