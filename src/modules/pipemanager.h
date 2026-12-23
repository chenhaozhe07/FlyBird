#ifndef FLYBIRD_PIPEMANAGER_H
#define FLYBIRD_PIPEMANAGER_H

#include "difficulty.h"
#include "obstacle.h"

#include <QGraphicsScene>
#include <QList>
#include <QPointer>

class PipeManager
{
public:
    PipeManager() = default;
    ~PipeManager();

    // 禁止拷贝：PipeManager 持有并负责释放场景中的 Obstacle 指针
    PipeManager(const PipeManager&) = delete;
    PipeManager& operator=(const PipeManager&) = delete;

    // 开局 / 重开：清空旧管道，应用难度配置，并立即生成第一组
    void reset(QGraphicsScene* scene, const DifficultyConfig& config,
               bool spawnImmediately = true);

    // 清空场上所有管道（从场景移除并 delete）
    void clear();

    // 只切换难度参数（不清场）。用于"设置界面改了难度但下一局才生效"的场景。
    void setDifficulty(const DifficultyConfig& config) { m_config = config; }
    const DifficultyConfig& config() const { return m_config; }

    // 推进一帧。
    //   dtSeconds : 本帧时长（秒），例如 60FPS 为 1.0/60.0
    //   birdX     : 小鸟当前的 x（计分判据：管道右边缘 < birdX 即已穿过）
    // 返回值：本帧"新穿过"的管道数（通常是 0 或 1）。计分由调用方决定加多少。
    int advance(qreal dtSeconds, qreal birdX);

    const QList<Obstacle*>& obstacles() const { return m_pipes; }

private:
    void spawnOne();
    void destroyAt(int index);

    // QPointer：场景被销毁后自动置空，避免析构时访问野指针
    QPointer<QGraphicsScene> m_scene;
    DifficultyConfig m_config = DifficultyConfig::forLevel(Difficulty::Normal);
    QList<Obstacle*> m_pipes;
};

#endif // FLYBIRD_PIPEMANAGER_H