#ifndef FLYBIRD_OVERLAYPANEL_H
#define FLYBIRD_OVERLAYPANEL_H

#include <QGraphicsObject>
#include <QStringList>

class QGraphicsTextItem;
class UiButton;

class OverlayPanel : public QGraphicsObject
{
    Q_OBJECT

public:
    explicit OverlayPanel(QGraphicsItem* parent = nullptr);

    QRectF boundingRect() const override;
    void paint(QPainter* painter, const QStyleOptionGraphicsItem* option,
               QWidget* widget) override;

    void setCardRect(const QRectF& rect);
    void setTitle(const QString& title);
    void setLines(const QStringList& lines);          // 每项一行，自动居中
    void setHighlightLine(int index, const QColor& color);  // 例如 NEW BEST 用金色

    void setButtons(const QStringList& texts);        // 重建按钮
    int  buttonCount() const;

    void showPanel();
    void hidePanel();

signals:
    void buttonClicked(int index);

private:
    void relayout();

    QRectF  m_card{ 40, 150, 320, 300 };
    QString m_title;
    QStringList m_lines;

    QGraphicsTextItem*       m_titleItem = nullptr;
    QList<QGraphicsTextItem*> m_lineItems;
    QList<UiButton*>         m_buttons;
    int                      m_highlightIndex = -1;
    QColor                   m_highlightColor{ 226, 148, 40 };
};

#endif // FLYBIRD_OVERLAYPANEL_H