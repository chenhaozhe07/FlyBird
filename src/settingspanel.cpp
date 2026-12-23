#include "settingspanel.h"

#include "stageconstants.h"
#include "uiwidgets.h"

#include <QApplication>
#include <QFont>
#include <QGraphicsTextItem>
#include <QPainter>
#include <QPainterPath>
#include <QPen>

namespace {

const QRectF kCard(30, 70, 340, 380);

QFont uiFont(int pointSize, bool bold = false)
{
    QFont font = QApplication::font();
    font.setPointSize(pointSize);
    font.setBold(bold);
    return font;
}

QGraphicsTextItem* makeLabel(QGraphicsItem* parent, const QString& text,
                             int pointSize, const QColor& color,
                             const QPointF& pos, bool bold = false)
{
    auto* item = new QGraphicsTextItem(text, parent);
    item->setFont(uiFont(pointSize, bold));
    item->setDefaultTextColor(color);
    item->setPos(pos);
    return item;
}

} // namespace

SettingsPanel::SettingsPanel(QGraphicsItem* parent)
    : QGraphicsObject(parent)
{
    setData(kUiItemDataKey, QString::fromLatin1(kUiItemMark));
    setAcceptedMouseButtons(Qt::LeftButton);
    setZValue(200);

    m_title = makeLabel(this, QStringLiteral("游戏设置"), 16, QColor(214, 74, 45),
                        QPointF(0, kCard.top() + 12), true);
    m_title->setPos((Stage::SceneWidth - m_title->boundingRect().width()) / 2.0,
                    kCard.top() + 12);

    m_diffLabel = makeLabel(this, QStringLiteral("难度"), 10, QColor(90, 96, 108),
                            QPointF(52, 118));

    const QStringList diffNames{ QStringLiteral("简单"), QStringLiteral("普通"),
                                 QStringLiteral("困难") };
    for (int i = 0; i < diffNames.size(); ++i) {
        auto* button = new UiButton(diffNames.at(i), this);
        button->setSize(QSizeF(92, 32));
        button->setPos(52 + i * 102, 140);
        connect(button, &UiButton::clicked, this, [this, i]() {
            m_level = static_cast<Difficulty>(i);
            syncUi();
        });
        m_diffButtons.append(button);
    }

    m_sfxLabel = makeLabel(this, QStringLiteral("音效"), 10, QColor(90, 96, 108),
                           QPointF(52, 188));

    m_sfxButton = new UiButton(QStringLiteral("开"), this);
    m_sfxButton->setSize(QSizeF(120, 32));
    m_sfxButton->setPos(52, 210);
    connect(m_sfxButton, &UiButton::clicked, this, [this]() {
        m_sfxEnabled = !m_sfxEnabled;
        syncUi();
    });

    m_volumeLabel = makeLabel(this, QStringLiteral("音量"), 10, QColor(90, 96, 108),
                              QPointF(200, 188));

    m_volumeSlider = new UiSlider(70, this);
    // BUG-004：卡片右边界是 x=370，滑动条起点 198，可用宽度只剩 148，
    // 原先 UiSlider 宽度写死 240，超出卡片与画布；这里显式收窄到卡片内。
    m_volumeSlider->setWidth(148);
    m_volumeSlider->setPos(198, 210);
    m_volumeSlider->setValue(70);

    m_defaultButton = new UiButton(QStringLiteral("恢复默认"), this);
    m_defaultButton->setSize(QSizeF(136, 32));
    m_defaultButton->setPos(52, 336);
    connect(m_defaultButton, &UiButton::clicked, this, [this]() {
        // SRS 4.4.4：恢复默认（默认难度普通、音效开、音量 70%）
        m_level = Difficulty::Normal;
        m_sfxEnabled = true;
        m_volumeSlider->setValue(70);
        syncUi();
    });

    m_saveButton = new UiButton(QStringLiteral("保存"), this);
    m_saveButton->setSize(QSizeF(136, 32));
    m_saveButton->setPos(212, 336);
    connect(m_saveButton, &UiButton::clicked, this, [this]() {
        emit saveRequested(m_level, m_sfxEnabled, m_volumeSlider->value());
    });

    m_backButton = new UiButton(QStringLiteral("返回"), this);
    m_backButton->setSize(QSizeF(296, 32));
    m_backButton->setPos(52, 382);
    connect(m_backButton, &UiButton::clicked, this, [this]() {
        emit canceled();
    });

    setVisible(false);
    syncUi();
}

QRectF SettingsPanel::boundingRect() const
{
    return QRectF(0, 0, Stage::SceneWidth, Stage::SceneHeight);
}

void SettingsPanel::paint(QPainter* painter, const QStyleOptionGraphicsItem*, QWidget*)
{
    painter->setRenderHint(QPainter::Antialiasing, true);

    painter->setPen(Qt::NoPen);
    painter->setBrush(QColor(0, 0, 0, 145));
    painter->drawRect(boundingRect());

    QPainterPath card;
    card.addRoundedRect(kCard, 14, 14);
    painter->setBrush(QColor(255, 250, 240, 250));
    painter->setPen(QPen(QColor(90, 78, 60), 2));
    painter->drawPath(card);
}

void SettingsPanel::open(Difficulty level, bool sfxEnabled, int volume)
{
    m_level = level;
    m_sfxEnabled = sfxEnabled;
    m_volumeSlider->setValue(volume);
    syncUi();
    setVisible(true);
}

void SettingsPanel::closePanel()
{
    setVisible(false);
}

void SettingsPanel::syncUi()
{
    for (int i = 0; i < m_diffButtons.size(); ++i) {
        m_diffButtons.at(i)->setChecked(static_cast<int>(m_level) == i);
    }
    m_sfxButton->setText(m_sfxEnabled ? QStringLiteral("开") : QStringLiteral("关"));
    m_sfxButton->setChecked(m_sfxEnabled);
    m_volumeSlider->setEnabledStyle(m_sfxEnabled);
    m_volumeLabel->setDefaultTextColor(m_sfxEnabled ? QColor(90, 96, 108)
                                                   : QColor(176, 180, 186));
    update();
}