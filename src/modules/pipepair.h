#ifndef FLYBIRD_PIPEPAIR_H
#define FLYBIRD_PIPEPAIR_H

#include "difficulty.h"
#include "obstacle.h"

#include <QGraphicsPixmapItem>
#include <QPainterPath>

// ============================================================================
// PipePair：一组上下管道（SRS 4.2.3）
//
//   y=0   ┌──────┐  ← 上管道（pipe-green.png 垂直翻转，管帽朝下）
//         │      │
//         │      │  height = topHeight
//   y=a   └──────┘
//         ┌──────┐  ← 间隙 gap（安全飞行区，绝不能参与碰撞）
//   y=b   └──────┘
//         │      │  ← 下管道（正立，管帽朝上）
//         │      │  height = 600 - a - gap
//   y=560 ────────  ← 地面
// ============================================================================

class PipePair : public Obstacle
{
public:
    explicit PipePair(const DifficultyConfig& config, QGraphicsItem* parent = nullptr);

    // 每帧左移：distance = speed(px/s) * dt(s)
    void advanceMotion(qreal dtSeconds) override;

    QList<QRectF> solidRects() const override;

    // 外接矩形（包含间隙）——只用于绘制/调试，**不要**用于碰撞
    QRectF boundingRect() const override;

    // 精确碰撞形状（两块柱子，不含间隙）
    QPainterPath shape() const override;

    int  topHeight()   const { return m_topHeight; }
    int  gap()         const { return m_gap; }
    int  gapTopY()     const { return m_topHeight; }
    int  gapBottomY()  const { return m_topHeight + m_gap; }

private:
    QGraphicsPixmapItem* m_topItem    = nullptr;
    QGraphicsPixmapItem* m_bottomItem = nullptr;

    int   m_width      = 52;
    int   m_gap        = 180;
    int   m_topHeight  = 100;
    int   m_bottomHeight = 100;
    qreal m_speedPxPerSec = 300.0;
};

#endif // FLYBIRD_PIPEPAIR_H