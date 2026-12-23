#include "bird.h"
#include "stageconstants.h"

#include <QGraphicsScene>

namespace {

const QPixmap& midFlapPixmap()
{
    static const QPixmap pm = QPixmap(QStringLiteral(":/assets/images/bluebird-midflap.png"))
    .scaled(Stage::BirdWidth, Stage::BirdHeight,
            Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    return pm;
}

const QPixmap& upFlapPixmap()
{
    static const QPixmap pm = QPixmap(QStringLiteral(":/assets/images/bluebird-upflap.png"))
    .scaled(Stage::BirdWidth, Stage::BirdHeight,
            Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    return pm;
}

const QPixmap& downFlapPixmap()
{
    static const QPixmap pm = QPixmap(QStringLiteral(":/assets/images/bluebird-downflap.png"))
    .scaled(Stage::BirdWidth, Stage::BirdHeight,
            Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    return pm;
}

} // namespace

Bird::Bird()
    : velocity(0), gravity(0.5), lift(-8.5), m_rotation(0), m_flapHoldTimer(0)
{
    setPixmap(midFlapPixmap());
    setPos(Stage::BirdX, 300);
    setRotation(0.0);
}

void Bird::flap()
{
    velocity = lift;
    setPixmap(upFlapPixmap());
    m_flapHoldTimer = 8; // 维持上扇翅8个逻辑帧，解决一闪而过
}

void Bird::updatePosition()
{
    updatePosition(1.0);
}

void Bird::updatePosition(qreal frameScale)
{
    // 重力叠加
    velocity += gravity * frameScale;

    // 最大下落速度限制 SRS P0
    if(velocity > maxFallSpeed)
    {
        velocity = maxFallSpeed;
    }

    setY(y() + velocity * frameScale);

    // 顶部钳位，不致死
    if (y() < 0) {
        setY(0);
        velocity = 0;
    }

    // 扑翼计时递减
    if(m_flapHoldTimer > 0)
    {
        m_flapHoldTimer -= frameScale;
    }
    else
    {
        setPixmap(downFlapPixmap());
    }

    // 根据速度插值计算旋转角度 -25 ~ +70
    qreal t = qBound(0.0, (velocity + 10.0)/22.0, 1.0);
    m_rotation = rotUp + t * (rotDown - rotUp);
    setRotation(m_rotation);
}

void Bird::reset()
{
    velocity = 0;
    m_rotation = 0;
    m_flapHoldTimer = 0;
    setRotation(0.0);
    setPixmap(midFlapPixmap());
    setPos(Stage::BirdX, 300);
}
