#include "overlaypanel.h"

#include "stageconstants.h"
#include "uiwidgets.h"

#include <QApplication>
#include <QFont>
#include <QGraphicsTextItem>
#include <QPainter>
#include <QPainterPath>
#include <QPen>

namespace {

QFont uiFont(int pointSize, bool bold = false)
{
    QFont font = QApplication::font();
    font.setPointSize(pointSize);
    font.setBold(bold);
    return font;
}

} // namespace

OverlayPanel::OverlayPanel(QGraphicsItem* parent)
    : QGraphicsObject(parent)
{
    setData(kUiItemDataKey, QString::fromLatin1(kUiItemMark));
    setAcceptedMouseButtons(Qt::LeftButton);   // 吃掉点击，避免"点结算画面 = 重开"
    setZValue(100);

    m_titleItem = new QGraphicsTextItem(this);
    m_titleItem->setDefaultTextColor(QColor(214, 74, 45));
    m_titleItem->setFont(uiFont(18, true));

    setVisible(false);
}

QRectF OverlayPanel::boundingRect() const
{
    return QRectF(0, 0, Stage::SceneWidth, Stage::SceneHeight);
}

void OverlayPanel::paint(QPainter* painter, const QStyleOptionGraphicsItem*, QWidget*)
{
    painter->setRenderHint(QPainter::Antialiasing, true);

    // 半透明遮罩：冻结的终局画面仍隐约可见（SRS 4.4.3）
    painter->setPen(Qt::NoPen);
    painter->setBrush(QColor(0, 0, 0, 145));
    painter->drawRect(boundingRect());

    // 卡片
    QPainterPath card;
    card.addRoundedRect(m_card, 14, 14);
    painter->setBrush(QColor(255, 250, 240, 250));
    painter->setPen(QPen(QColor(90, 78, 60), 2));
    painter->drawPath(card);
}

void OverlayPanel::setCardRect(const QRectF& rect)
{
    m_card = rect;
    relayout();
}

void OverlayPanel::setTitle(const QString& title)
{
    m_title = title;
    m_titleItem->setPlainText(title);
    relayout();
}

void OverlayPanel::setLines(const QStringList& lines)
{
    m_lines = lines;

    while (m_lineItems.size() > m_lines.size()) {
        delete m_lineItems.takeLast();
    }
    while (m_lineItems.size() < m_lines.size()) {
        auto* item = new QGraphicsTextItem(this);
        item->setDefaultTextColor(QColor(70, 70, 70));
        item->setFont(uiFont(10));
        m_lineItems.append(item);
    }
    for (int i = 0; i < m_lineItems.size(); ++i) {
        m_lineItems.at(i)->setPlainText(m_lines.at(i));
        m_lineItems.at(i)->setDefaultTextColor(
            i == m_highlightIndex ? m_highlightColor : QColor(70, 70, 70));
        m_lineItems.at(i)->setFont(uiFont(i == m_highlightIndex ? 11 : 10,
                                        i == m_highlightIndex));
    }
    relayout();
}

void OverlayPanel::setHighlightLine(int index, const QColor& color)
{
    m_highlightIndex = index;
    m_highlightColor = color;
}

void OverlayPanel::setButtons(const QStringList& texts)
{
    for (UiButton* button : m_buttons) {
        delete button;
    }
    m_buttons.clear();

    for (int i = 0; i < texts.size(); ++i) {
        auto* button = new UiButton(texts.at(i), this);
        button->setSize(QSizeF(210, 34));
        connect(button, &UiButton::clicked, this, [this, i]() {
            emit buttonClicked(i);
        });
        m_buttons.append(button);
    }
    relayout();
}

int OverlayPanel::buttonCount() const
{
    return m_buttons.size();
}

void OverlayPanel::relayout()
{
    // 标题：卡片顶部下方，水平居中
    const qreal titleY = m_card.top() + 14;
    m_titleItem->setPos((Stage::SceneWidth - m_titleItem->boundingRect().width()) / 2.0, titleY);

    // 文字行：标题下方，等间距
    qreal y = titleY + m_titleItem->boundingRect().height() + 12;
    for (QGraphicsTextItem* item : m_lineItems) {
        item->setPos((Stage::SceneWidth - item->boundingRect().width()) / 2.0, y);
        y += item->boundingRect().height() + 4;
    }

    // 按钮：从卡片底部向上堆叠
    const qreal gap = 8.0;
    qreal total = 0.0;
    for (UiButton* button : m_buttons) {
        total += button->boundingRect().height();
    }
    if (!m_buttons.isEmpty()) {
        total += gap * (m_buttons.size() - 1);
    }
    qreal buttonY = m_card.bottom() - 16 - total;
    for (UiButton* button : m_buttons) {
        button->setPos((Stage::SceneWidth - button->boundingRect().width()) / 2.0, buttonY);
        buttonY += button->boundingRect().height() + gap;
    }
}

void OverlayPanel::showPanel()
{
    relayout();
    setVisible(true);
}

void OverlayPanel::hidePanel()
{
    setVisible(false);
}