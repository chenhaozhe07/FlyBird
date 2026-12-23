#include "pipepair.h"
#include "stageconstants.h"

#include <QPixmap>
#include <QTransform>

namespace {

const QPixmap& rawPipeTexture()
{
    static const QPixmap pm(QStringLiteral(":/assets/images/pipe-green.png"));
    return pm;
}

// 上管道 = 原图垂直翻转（管帽朝下）。缓存起来，避免每组管道都做一次 transformed()。
const QPixmap& flippedPipeTexture()
{
    static const QPixmap pm = []() {
        return rawPipeTexture().transformed(QTransform().scale(1.0, -1.0));
    }();
    return pm;
}

} // namespace

PipePair::PipePair(const DifficultyConfig& config, QGraphicsItem* parent)
    : Obstacle(parent)
    , m_width(config.pipeWidth)
    , m_gap(config.gap)
    , m_speedPxPerSec(config.speedPxPerSec)
{
    // --- 1. 随机高度（SRS 4.2.3：topHeight ∈ [80, 560 - gap - 80]）----------
    m_topHeight    = config.randomTopHeight();
    m_bottomHeight = Stage::SceneHeight - m_topHeight - m_gap;
    if (m_bottomHeight < config.pipeMinVisible) {
        // 理论上不会发生；配置写错时兜底，保证不出现"负高度管道"
        m_topHeight    = Stage::SceneHeight - m_gap - config.pipeMinVisible;
        m_bottomHeight = config.pipeMinVisible;
    }

    // --- 2. 创建两个子图元 ---------------------------------------------------
    m_topItem    = new QGraphicsPixmapItem();
    m_bottomItem = new QGraphicsPixmapItem();

    m_topItem->setPixmap(flippedPipeTexture().scaled(
        m_width, m_topHeight, Qt::IgnoreAspectRatio, Qt::SmoothTransformation));
    m_bottomItem->setPixmap(rawPipeTexture().scaled(
        m_width, m_bottomHeight, Qt::IgnoreAspectRatio, Qt::SmoothTransformation));

    m_topItem->setTransformationMode(Qt::SmoothTransformation);
    m_bottomItem->setTransformationMode(Qt::SmoothTransformation);

    addToGroup(m_topItem);
    addToGroup(m_bottomItem);

    // --- 3. 摆位（组内坐标）--------------------------------------------------
    m_topItem->setPos(0, 0);                            // 上管道贴顶
    m_bottomItem->setPos(0, m_topHeight + m_gap);       // 下管道接在间隙下方

    // --- 4. 整组出现在场景右侧边缘（SRS：x = 400）----------------------------
    setPos(Stage::PipeSpawnX, 0);
}

void PipePair::advanceMotion(qreal dtSeconds)
{
    if (dtSeconds <= 0.0) {
        return;
    }
    setX(x() - m_speedPxPerSec * dtSeconds);
}

QList<QRectF> PipePair::solidRects() const
{
    // 只看两根柱体，**不含间隙**
    QList<QRectF> rects;
    rects.reserve(2);
    rects.append(QRectF(0, 0, m_width, m_topHeight));
    rects.append(QRectF(0, m_topHeight + m_gap, m_width, m_bottomHeight));
    return rects;
}

QRectF PipePair::boundingRect() const
{
    // 外接矩形：包含间隙。仅用于绘制范围/调试框，不用于碰撞。
    return QRectF(0, 0, m_width, m_topHeight + m_gap + m_bottomHeight);
}

QPainterPath PipePair::shape() const
{
    // 精确碰撞形状：两个矩形，中间留空。
    // collidesWithItem() 默认按 shape() 判定，所以只要覆写它，
    // 小鸟从空隙穿过时就不会误报碰撞。
    QPainterPath path;
    const QList<QRectF> rects = solidRects();
    for (const QRectF& rect : rects) {
        path.addRect(rect);
    }
    return path;
}