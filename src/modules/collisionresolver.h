#ifndef FLYBIRD_COLLISIONRESOLVER_H
#define FLYBIRD_COLLISIONRESOLVER_H

#include "obstacle.h"

#include <QList>
#include <QRectF>

class QGraphicsItem;

// ============================================================================
// CollisionResolver：碰撞检测（SRS 4.3.1）
//
// 采用 SRS 要求的两级策略：
//   第一级 AABB：矩形相交，O(1) 且极快，用来快速排除绝大多数管道；
//   第二级 形状：QPainterPath 相交，精度高但慢，只对候选对象执行。
//
// 小鸟一侧做 2~3 px 内缩（SRS 原文），消除"贴边即死"的挫败感。
// ============================================================================

class CollisionResolver
{
public:
    enum class HitType {
        None,
        Pipe,     // 撞到上/下管道
        Ground    // 坠地（SRS 4.3.1：底部触地致死）
    };

    struct Result {
        HitType   type     = HitType::None;
        QRectF    birdRect;               // 参与判定的包围盒（便于调试/画框）
        Obstacle* obstacle = nullptr;     // 撞到的那组管道（Ground 时为 nullptr）
    };

    static Result check(const QGraphicsItem* bird,
                        const QList<Obstacle*>& obstacles,
                        qreal groundY,
                        qreal inset = 2.5);
};

#endif // FLYBIRD_COLLISIONRESOLVER_H