#ifndef BIRD_H
#define BIRD_H

#include <QGraphicsPixmapItem>
#include <QPixmap>

class Bird : public QGraphicsPixmapItem {
public:
    Bird();
    void flap();
    void updatePosition();
    // frameScale = dt *60，60帧基准倍率
    void updatePosition(qreal frameScale);
    void reset();

private:
    qreal velocity;
    qreal gravity;
    qreal lift;
    qreal m_rotation;       // 小鸟旋转角度
    static constexpr qreal maxFallSpeed = 12.0; // 最大下落速度 SRS
    static constexpr qreal rotUp = -25.0;
    static constexpr qreal rotDown = 70.0;

    qreal m_flapHoldTimer; // 维持upflap的时间，单位：60FPS帧计数
};

#endif // BIRD_H
