#include "obstacle.h"

Obstacle::Obstacle(QGraphicsItem* parent)
    : QGraphicsItemGroup(parent)
{
    // 障碍物自己管理子图元，不希望被外部裁剪
    setFlag(QGraphicsItem::ItemClipsChildrenToShape, false);
}

QList<QRectF> Obstacle::solidRectsInScene() const
{
    QList<QRectF> result;
    const QPointF offset = pos();   // 组本身不旋转不缩放，pos() 即平移量
    const QList<QRectF> local = solidRects();
    result.reserve(local.size());
    for (const QRectF& rect : local) {
        result.append(rect.translated(offset));
    }
    return result;
}

QRectF Obstacle::solidBounds() const
{
    QRectF bounds;
    const QList<QRectF> local = solidRects();
    for (const QRectF& rect : local) {
        bounds = bounds.isNull() ? rect : bounds.united(rect);
    }
    return bounds;
}

qreal Obstacle::rightEdge() const
{
    return x() + solidBounds().right();
}

bool Obstacle::isOffScreen(qreal leftBound) const
{
    return rightEdge() < leftBound;
}