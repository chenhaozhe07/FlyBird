#ifndef FLYBIRD_OBSTACLE_H
#define FLYBIRD_OBSTACLE_H

#include <QGraphicsItemGroup>
#include <QList>
#include <QRectF>


class Obstacle : public QGraphicsItemGroup
{
public:
    explicit Obstacle(QGraphicsItem* parent = nullptr);
    ~Obstacle() override = default;

    // 按时间推进运动。dt 单位为秒；必须用 dt 而不是"每帧固定像素"，
    // 否则帧率一变（60FPS -> 30FPS）游戏速度就整体变慢。
    virtual void advanceMotion(qreal dtSeconds) = 0;

    // 实体碰撞区域（组内坐标，不含间隙）
    virtual QList<QRectF> solidRects() const = 0;

    // 实体碰撞区域（场景坐标，供 AABB 粗筛直接用）
    QList<QRectF> solidRectsInScene() const;

    // 实体区域的外接矩形（组内坐标）
    QRectF solidBounds() const;

    // 实体区域最右边缘的场景 x 坐标（计分判据：rightEdge() < birdX 视为已穿过）
    qreal rightEdge() const;

    // 是否已完全移出场景左边界（回收判据：rightEdge() < leftBound）
    bool isOffScreen(qreal leftBound = 0.0) const;

    // 计分状态：isPassed 由 public 成员改为封装在基类里（原型中它是 public bool，
    // 任何代码都能改，属于封装破坏）
    bool hasPassed() const { return m_passed; }
    void markPassed()     { m_passed = true; }
    void resetPassed()    { m_passed = false; }

private:
    bool m_passed = false;
};

#endif // FLYBIRD_OBSTACLE_H