#include "pipemanager.h"
#include "pipepair.h"
#include "stageconstants.h"

#include <QGraphicsScene>

PipeManager::~PipeManager()
{
    clear();
}

void PipeManager::reset(QGraphicsScene* scene, const DifficultyConfig& config,
                        bool spawnImmediately)
{
    // 注意顺序：先按旧场景把老管道摘掉并释放，再切换到新场景/新难度
    clear();
    m_scene  = scene;
    m_config = config;

    if (m_scene && spawnImmediately) {
        spawnOne();
    }
}

void PipeManager::clear()
{
    for (Obstacle* pipe : m_pipes) {
        if (!pipe) {
            continue;
        }
        if (m_scene) {
            m_scene->removeItem(pipe);
        }
        delete pipe;   // Obstacle 派生类在这里被虚析构正确释放（多态的体现）
    }
    m_pipes.clear();
}

int PipeManager::advance(qreal dtSeconds, qreal birdX)
{
    if (!m_scene) {
        return 0;
    }
    if (dtSeconds <= 0.0) {
        dtSeconds = 1.0 / 60.0;
    }

    // --- 1. 生成（SRS 4.2.3）------------------------------------------------
    // 场上无管道，或上一组已左移到 x <= 400 - 220 = 180，则生成下一组。
    const bool needSpawn = m_pipes.isEmpty()
            || (m_pipes.last()->x() <= Stage::PipeSpawnX - m_config.spawnSpacing);
    if (needSpawn) {
        spawnOne();
    }

    // --- 2. 移动 / 计分 / 回收 ----------------------------------------------
    int newlyPassed = 0;
    for (int i = m_pipes.size() - 1; i >= 0; --i) {
        Obstacle* pipe = m_pipes.at(i);
        if (!pipe) {
            m_pipes.removeAt(i);
            continue;
        }

        pipe->advanceMotion(dtSeconds);

        // 计分：管道整体越过小鸟左边缘，且从未计过分（SRS 4.3.2）
        if (!pipe->hasPassed() && pipe->rightEdge() < birdX) {
            pipe->markPassed();
            ++newlyPassed;
        }

        // 回收：完全移出左侧边界（x + width < 0），防止长局内存泄漏（SRS 4.2.3）
        if (pipe->isOffScreen(0.0)) {
            destroyAt(i);
        }
    }

    return newlyPassed;
}

void PipeManager::spawnOne()
{
    if (!m_scene) {
        return;
    }
    auto* pipe = new PipePair(m_config);
    m_scene->addItem(pipe);
    m_pipes.append(pipe);
}

void PipeManager::destroyAt(int index)
{
    if (index < 0 || index >= m_pipes.size()) {
        return;
    }
    Obstacle* pipe = m_pipes.takeAt(index);
    if (!pipe) {
        return;
    }
    if (m_scene) {
        m_scene->removeItem(pipe);
    }
    delete pipe;
}