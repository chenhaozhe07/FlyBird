#ifndef FLYBIRD_UIWIDGETS_H
#define FLYBIRD_UIWIDGETS_H

#include <QGraphicsObject>
#include <QSizeF>
#include <QString>

class QGraphicsSceneMouseEvent;
class QGraphicsSceneHoverEvent;

constexpr int kUiItemDataKey = 0;
const char* const kUiItemMark = "ui";

class UiButton : public QGraphicsObject
{
    Q_OBJECT

public:
    // 图标按钮（暂停 / 播放 / 喇叭），图标用矢量画，不需要素材
    enum class Glyph { None, Pause, Play, SoundOn, SoundOff };

    explicit UiButton(const QString& text, QGraphicsItem* parent = nullptr);

    QRectF boundingRect() const override;
    void paint(QPainter* painter, const QStyleOptionGraphicsItem* option,
               QWidget* widget) override;

    void setText(const QString& text);
    QString text() const { return m_text; }

    void setSize(const QSizeF& size);
    void setGlyph(Glyph glyph);
    void setChecked(bool checked);          // 单选 / 开关的选中态外观
    bool isChecked() const { return m_checked; }
    void setFontPointSize(int pointSize);
    void setCompact(bool compact);          // 图标按钮：去掉圆角外框的厚重感

signals:
    void clicked();

protected:
    void mousePressEvent(QGraphicsSceneMouseEvent* event) override;
    void mouseReleaseEvent(QGraphicsSceneMouseEvent* event) override;
    void hoverEnterEvent(QGraphicsSceneHoverEvent* event) override;
    void hoverLeaveEvent(QGraphicsSceneHoverEvent* event) override;

private:
    void drawGlyph(QPainter* painter);

    QString  m_text;
    QSizeF   m_size{ 140.0, 34.0 };
    int      m_fontPointSize = 10;
    Glyph    m_glyph = Glyph::None;
    bool     m_hover = false;
    bool     m_pressed = false;
    bool     m_checked = false;
    bool     m_compact = false;
};

// ---------------------------------------------------------------------------
// 音量滑动条（SRS 4.4.4：0% ~ 100%）
// 支持点击定位与按住拖动
// ---------------------------------------------------------------------------
class UiSlider : public QGraphicsObject
{
    Q_OBJECT

public:
    explicit UiSlider(int value = 70, QGraphicsItem* parent = nullptr);

    QRectF boundingRect() const override;
    void paint(QPainter* painter, const QStyleOptionGraphicsItem* option,
               QWidget* widget) override;

    int  value() const { return m_value; }
    void setValue(int value);               // 自动夹到 [0, 100]
    void setWidth(qreal width);             // 轨道总宽度（含右侧百分比文字区）
    void setEnabledStyle(bool enabled);     // 静音时置灰

signals:
    void valueChanged(int value);

protected:
    void mousePressEvent(QGraphicsSceneMouseEvent* event) override;
    void mouseMoveEvent(QGraphicsSceneMouseEvent* event) override;
    void mouseReleaseEvent(QGraphicsSceneMouseEvent* event) override;

private:
    void applyFromX(qreal x);

    int   m_value = 70;
    bool  m_dragging = false;
    bool  m_enabledStyle = true;
    qreal m_width = 240.0;          // 默认宽度；面板内用 setWidth() 收窄，避免越界
    QRectF m_trackRect;
};

// 判断场景坐标 (scenePos) 处的点击是否落在界面控件上（防误触）
bool isUiHit(QGraphicsScene* scene, const QPointF& scenePos);

#endif // FLYBIRD_UIWIDGETS_H