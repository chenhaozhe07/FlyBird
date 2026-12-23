#include "uiwidgets.h"

#include <QApplication>
#include <QFont>
#include <QGraphicsScene>
#include <QGraphicsSceneHoverEvent>
#include <QGraphicsSceneMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QStyleOptionGraphicsItem>

namespace {

QFont uiFont(int pointSize, bool bold = false)
{
    QFont font = QApplication::font();
    font.setPointSize(pointSize);
    font.setBold(bold);
    return font;
}

} // namespace

bool isUiHit(QGraphicsScene* scene, const QPointF& scenePos)
{
    if (!scene) {
        return false;
    }
    const QList<QGraphicsItem*> items = scene->items(scenePos);
    for (QGraphicsItem* item : items) {
        for (QGraphicsItem* node = item; node; node = node->parentItem()) {
            if (node->data(kUiItemDataKey).toString() == QLatin1String(kUiItemMark)) {
                return true;
            }
        }
    }
    return false;
}

// ===========================================================================
// UiButton
// ===========================================================================
UiButton::UiButton(const QString& text, QGraphicsItem* parent)
    : QGraphicsObject(parent)
    , m_text(text)
{
    setData(kUiItemDataKey, QString::fromLatin1(kUiItemMark));
    setAcceptHoverEvents(true);
    setAcceptedMouseButtons(Qt::LeftButton);
    setCursor(Qt::PointingHandCursor);
    setFlag(QGraphicsItem::ItemIsFocusable, false);
}

QRectF UiButton::boundingRect() const
{
    return QRectF(0, 0, m_size.width(), m_size.height());
}

void UiButton::setText(const QString& text)
{
    if (m_text == text) {
        return;
    }
    m_text = text;
    update();
}

void UiButton::setSize(const QSizeF& size)
{
    prepareGeometryChange();
    m_size = size;
    update();
}

void UiButton::setGlyph(UiButton::Glyph glyph)
{
    m_glyph = glyph;
    update();
}

void UiButton::setChecked(bool checked)
{
    if (m_checked == checked) {
        return;
    }
    m_checked = checked;
    update();
}

void UiButton::setFontPointSize(int pointSize)
{
    m_fontPointSize = pointSize;
    update();
}

void UiButton::setCompact(bool compact)
{
    m_compact = compact;
    update();
}

void UiButton::drawGlyph(QPainter* painter)
{
    const QRectF r = boundingRect();
    painter->setPen(Qt::NoPen);
    painter->setBrush(QColor(70, 78, 90));

    switch (m_glyph) {
    case Glyph::Pause: {
        const qreal w = 5.0;
        const qreal h = r.height() * 0.46;
        const qreal top = (r.height() - h) / 2.0;
        painter->drawRoundedRect(QRectF(r.center().x() - w - 2, top, w, h), 1.5, 1.5);
        painter->drawRoundedRect(QRectF(r.center().x() + 2, top, w, h), 1.5, 1.5);
        break;
    }
    case Glyph::Play: {
        QPainterPath path;
        const qreal h = r.height() * 0.46;
        const qreal top = (r.height() - h) / 2.0;
        path.moveTo(r.center().x() - h * 0.30, top);
        path.lineTo(r.center().x() + h * 0.44, r.center().y());
        path.lineTo(r.center().x() - h * 0.30, top + h);
        path.closeSubpath();
        painter->drawPath(path);
        break;
    }
    case Glyph::SoundOn:
    case Glyph::SoundOff: {
        QPainterPath speaker;
        const qreal cy = r.center().y();
        speaker.moveTo(r.center().x() - 9, cy - 4);
        speaker.lineTo(r.center().x() - 5, cy - 4);
        speaker.lineTo(r.center().x() - 1, cy - 8);
        speaker.lineTo(r.center().x() - 1, cy + 8);
        speaker.lineTo(r.center().x() - 5, cy + 4);
        speaker.lineTo(r.center().x() - 9, cy + 4);
        speaker.closeSubpath();
        painter->drawPath(speaker);

        if (m_glyph == Glyph::SoundOn) {
            painter->setBrush(Qt::NoBrush);
            painter->setPen(QPen(QColor(70, 78, 90), 1.6));
            painter->drawArc(QRectF(r.center().x() - 2, cy - 7, 12, 14), -55 * 16, 110 * 16);
            painter->drawArc(QRectF(r.center().x() - 2, cy - 11, 19, 22), -50 * 16, 100 * 16);
        } else {
            painter->setPen(QPen(QColor(190, 70, 60), 1.8));
            painter->drawLine(QPointF(r.center().x() + 3, cy - 6),
                              QPointF(r.center().x() + 12, cy + 6));
            painter->drawLine(QPointF(r.center().x() + 12, cy - 6),
                              QPointF(r.center().x() + 3, cy + 6));
        }
        break;
    }
    case Glyph::None:
    default:
        break;
    }
}

void UiButton::paint(QPainter* painter, const QStyleOptionGraphicsItem*, QWidget*)
{
    painter->setRenderHint(QPainter::Antialiasing, true);

    const QRectF r = boundingRect().adjusted(1, 1, -1, -1);

    QColor fill(255, 255, 255, 235);
    QColor border(120, 130, 145);
    if (m_checked) {
        fill = QColor(122, 196, 128, 245);       // 选中：绿色
        border = QColor(66, 140, 74);
    }
    if (m_compact) {
        fill = QColor(255, 255, 255, 150);       // HUD 半透明图标按钮
        border = QColor(90, 100, 115, 140);
    }
    if (m_hover) {
        fill = fill.lighter(108);
        border = QColor(60, 130, 200);           // 悬停高亮（SRS 5.4）
    }
    if (m_pressed) {
        fill = fill.darker(108);
    }

    painter->setPen(QPen(border, m_compact ? 1.0 : 1.4));
    painter->setBrush(fill);
    painter->drawRoundedRect(r, 7, 7);

    if (m_glyph != Glyph::None) {
        drawGlyph(painter);
        return;
    }

    painter->setPen(m_checked ? QColor(20, 60, 24) : QColor(45, 52, 64));
    painter->setFont(uiFont(m_fontPointSize, m_checked));
    painter->drawText(boundingRect(), Qt::AlignCenter, m_text);
}

void UiButton::mousePressEvent(QGraphicsSceneMouseEvent* event)
{
    if (event->button() != Qt::LeftButton) {
        event->ignore();
        return;
    }
    m_pressed = true;
    update();
    event->accept();          // 吃掉事件：不再传给 QGraphicsView，避免误触跳跃
}

void UiButton::mouseReleaseEvent(QGraphicsSceneMouseEvent* event)
{
    if (event->button() != Qt::LeftButton) {
        event->ignore();
        return;
    }
    const bool inside = boundingRect().contains(event->pos());
    m_pressed = false;
    update();
    event->accept();
    if (inside) {
        emit clicked();
    }
}

void UiButton::hoverEnterEvent(QGraphicsSceneHoverEvent* event)
{
    m_hover = true;
    update();
    event->accept();
}

void UiButton::hoverLeaveEvent(QGraphicsSceneHoverEvent* event)
{
    m_hover = false;
    m_pressed = false;
    update();
    event->accept();
}

// ===========================================================================
// UiSlider
// ===========================================================================
namespace {
// 滑动条内部几何：轨道左留白 + 右侧百分比文字区（三者相加必须 ≤ m_width，
// 否则旋钮或文字会画到面板外面 —— BUG-004 的根因就是宽度写死 240）
constexpr qreal kSliderTrackLeft = 10.0;
constexpr qreal kSliderTextWidth = 46.0;
constexpr qreal kSliderTextGap   = 8.0;

// 轨道（滑块中心可移动的区间），高度不参与计算
QRectF sliderTrackSpan(qreal width)
{
    const qreal left  = kSliderTrackLeft;
    const qreal right = width - kSliderTextWidth - kSliderTextGap;
    return QRectF(left, 0.0, qMax(0.0, right - left), 0.0);
}
} // namespace

UiSlider::UiSlider(int value, QGraphicsItem* parent)
    : QGraphicsObject(parent)
    , m_value(qBound(0, value, 100))
{
    setData(kUiItemDataKey, QString::fromLatin1(kUiItemMark));
    setAcceptedMouseButtons(Qt::LeftButton);
    setCursor(Qt::PointingHandCursor);
}

QRectF UiSlider::boundingRect() const
{
    return QRectF(0, 0, m_width, 30);
}

void UiSlider::setWidth(qreal width)
{
    const qreal clamped = qMax(80.0, width);
    if (qFuzzyCompare(clamped, m_width)) {
        return;
    }
    prepareGeometryChange();      // 改变 boundingRect 前必须调用
    m_width = clamped;
    update();
}

void UiSlider::setValue(int value)
{
    const int clamped = qBound(0, value, 100);
    if (clamped == m_value) {
        return;
    }
    m_value = clamped;
    update();
    emit valueChanged(m_value);
}

void UiSlider::setEnabledStyle(bool enabled)
{
    m_enabledStyle = enabled;
    update();
}

void UiSlider::applyFromX(qreal x)
{
    const QRectF span = sliderTrackSpan(m_width);
    if (span.width() <= 0.0) {
        return;
    }
    // 夹在 [0, 1]，拖动时超出轨道也只停在两端，不会越界
    const qreal ratio = qBound(0.0, (x - span.left()) / span.width(), 1.0);
    setValue(qRound(ratio * 100.0));
}

void UiSlider::paint(QPainter* painter, const QStyleOptionGraphicsItem*, QWidget*)
{
    painter->setRenderHint(QPainter::Antialiasing, true);

    const QRectF r = boundingRect();
    const QRectF span = sliderTrackSpan(r.width());
    const qreal knobRadius = 8.0;
    const qreal trackY = r.center().y();
    const qreal knobX = span.left() + span.width() * (m_value / 100.0);

    // 轨道
    painter->setPen(Qt::NoPen);
    painter->setBrush(QColor(214, 220, 228));
    painter->drawRoundedRect(QRectF(span.left(), trackY - 3, span.width(), 6), 3, 3);

    // 已填充部分
    if (m_enabledStyle) {
        painter->setBrush(QColor(110, 186, 118));
    } else {
        painter->setBrush(QColor(178, 184, 192));
    }
    painter->drawRoundedRect(QRectF(span.left(), trackY - 3, knobX - span.left(), 6), 3, 3);

    // 旋钮
    painter->setPen(QPen(QColor(255, 255, 255), 2));
    painter->setBrush(m_enabledStyle ? QColor(74, 150, 84) : QColor(150, 156, 165));
    painter->drawEllipse(QPointF(knobX, trackY), knobRadius, knobRadius);

    // 数值：固定占用轨道右侧的文字区，不会被旋钮压住，也不会超出卡片
    painter->setPen(m_enabledStyle ? QColor(70, 78, 90) : QColor(176, 180, 186));
    painter->setFont(uiFont(9));
    painter->drawText(QRectF(r.width() - kSliderTextWidth, 0, kSliderTextWidth, r.height()),
                      Qt::AlignRight | Qt::AlignVCenter,
                      QStringLiteral("%1%").arg(m_value));
}

void UiSlider::mousePressEvent(QGraphicsSceneMouseEvent* event)
{
    if (event->button() != Qt::LeftButton) {
        event->ignore();
        return;
    }
    m_dragging = true;
    applyFromX(event->pos().x());
    event->accept();
}

void UiSlider::mouseMoveEvent(QGraphicsSceneMouseEvent* event)
{
    if (!m_dragging) {
        event->ignore();
        return;
    }
    applyFromX(event->pos().x());
    event->accept();
}

void UiSlider::mouseReleaseEvent(QGraphicsSceneMouseEvent* event)
{
    m_dragging = false;
    event->accept();
}