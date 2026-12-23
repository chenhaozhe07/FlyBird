#include "collisionresolver.h"

#include <QGraphicsItem>
#include <QPainterPath>
#include <QTransform>

CollisionResolver::Result CollisionResolver::check(const QGraphicsItem* bird,
                                                   const QList<Obstacle*>& obstacles,
                                                   qreal groundY,
                                                   qreal inset)
{
    Result result;
    if (!bird) {
        return result;
    }

    const QRectF fullRect = bird->sceneBoundingRect();
    result.birdRect = fullRect;

    // --- 0. 坠地判定 ---------------------------------------------------------
    // SRS 4.3.1：小鸟底部触及地面线（y + birdHeight >= 560）即坠地死亡。
    // 这里用未内缩的完整包围盒，保证"视觉上碰到地面就死"，不因容错而穿地。
    if (fullRect.bottom() >= groundY) {
        result.type = HitType::Ground;
        return result;
    }

    // --- 1. 第一级：AABB 粗筛 -------------------------------------------------
    QRectF probeRect = fullRect;
    if (inset > 0.0) {
        probeRect = probeRect.adjusted(inset, inset, -inset, -inset);
    }
    if (probeRect.isEmpty()) {
        return result;
    }

    // 小鸟的真实形状映射到场景坐标（若 Bird 启用了 MaskShape，
    // 这里会自动变成按像素轮廓判定，本函数无需任何改动 —— 面向接口编程的好处）
    const QPainterPath birdPath = bird->sceneTransform().map(bird->shape());

    for (Obstacle* obstacle : obstacles) {
        if (!obstacle) {
            continue;
        }

        const QList<QRectF> solids = obstacle->solidRectsInScene();

        // 1.1 粗筛：任一实体矩形与小鸟包围盒相交，才进入精确判定
        bool candidate = false;
        for (const QRectF& solid : solids) {
            if (solid.intersects(probeRect)) {
                candidate = true;
                break;
            }
        }
        if (!candidate) {
            continue;
        }

        // --- 2. 第二级：形状精确判定（间隙不参与）----------------------------
        QPainterPath obstaclePath;
        for (const QRectF& solid : solids) {
            obstaclePath.addRect(solid);
        }

        if (obstaclePath.intersects(birdPath)) {
            result.type     = HitType::Pipe;
            result.obstacle = obstacle;
            result.birdRect = probeRect;
            return result;
        }
    }

    return result;
}