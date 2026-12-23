#include "recordspanel.h"

#include "difficulty.h"
#include "stageconstants.h"
#include "uiwidgets.h"

#include <QApplication>
#include <QDateTime>
#include <QFont>
#include <QGraphicsTextItem>
#include <QPainter>
#include <QPainterPath>
#include <QPen>

namespace {

const QRectF kCard(30, 50, 340, 500);
constexpr int kMaxRows = 10;

QFont uiFont(int pointSize, bool bold = false)
{
    QFont font = QApplication::font();
    font.setPointSize(pointSize);
    font.setBold(bold);
    return font;
}

QString formatTimestamp(const QString& iso)
{
    const QDateTime dt = QDateTime::fromString(iso, Qt::ISODate);
    if (!dt.isValid()) {
        return QStringLiteral("--");
    }
    return dt.toLocalTime().toString(QStringLiteral("MM-dd HH:mm"));
}

} // namespace

RecordsPanel::RecordsPanel(QGraphicsItem* parent)
    : QGraphicsObject(parent)
{
    setData(kUiItemDataKey, QString::fromLatin1(kUiItemMark));
    setAcceptedMouseButtons(Qt::LeftButton);
    setZValue(200);

    m_title = new QGraphicsTextItem(QStringLiteral("得分记录"), this);
    m_title->setFont(uiFont(16, true));
    m_title->setDefaultTextColor(QColor(214, 74, 45));
    m_title->setPos((Stage::SceneWidth - m_title->boundingRect().width()) / 2.0,
                    kCard.top() + 12);

    m_bestLine = new QGraphicsTextItem(this);
    m_bestLine->setFont(uiFont(12, true));
    m_bestLine->setDefaultTextColor(QColor(60, 60, 60));

    for (int i = 0; i < 3; ++i) {
        auto* line = new QGraphicsTextItem(this);
        line->setFont(uiFont(9));
        line->setDefaultTextColor(QColor(96, 100, 110));
        m_diffLines.append(line);
    }

    m_historyLabel = new QGraphicsTextItem(QStringLiteral("最近对局"), this);
    m_historyLabel->setFont(uiFont(10, true));
    m_historyLabel->setDefaultTextColor(QColor(90, 96, 108));
    m_historyLabel->setPos(52, 196);

    for (int i = 0; i < kMaxRows; ++i) {
        auto* line = new QGraphicsTextItem(this);
        line->setFont(uiFont(9));
        line->setDefaultTextColor(QColor(70, 74, 82));
        line->setPos(52, 218 + i * 22);
        m_historyLines.append(line);
    }

    m_clearButton = new UiButton(QStringLiteral("清空记录"), this);
    m_clearButton->setSize(QSizeF(136, 32));
    m_clearButton->setPos(52, 440);
    connect(m_clearButton, &UiButton::clicked, this, [this]() {
        if (!m_confirming) {
            m_confirming = true;          // 第一次点击：进入确认态
            updateButtons();
            return;
        }
        m_confirming = false;
        updateButtons();
        emit clearRequested();            // 第二次点击：真正清空
    });

    m_backButton = new UiButton(QStringLiteral("返回"), this);
    m_backButton->setSize(QSizeF(136, 32));
    m_backButton->setPos(212, 440);
    connect(m_backButton, &UiButton::clicked, this, [this]() {
        if (m_confirming) {
            m_confirming = false;         // 取消清空
            updateButtons();
            return;
        }
        emit closed();
    });

    setVisible(false);
}

QRectF RecordsPanel::boundingRect() const
{
    return QRectF(0, 0, Stage::SceneWidth, Stage::SceneHeight);
}

void RecordsPanel::paint(QPainter* painter, const QStyleOptionGraphicsItem*, QWidget*)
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

void RecordsPanel::open(const SaveData& data)
{
    m_data = data;
    m_confirming = false;
    refresh();
    updateButtons();
    setVisible(true);
}

void RecordsPanel::closePanel()
{
    setVisible(false);
}

void RecordsPanel::updateButtons()
{
    if (m_confirming) {
        m_clearButton->setText(QStringLiteral("确认清空"));
        m_clearButton->setChecked(true);
        m_backButton->setText(QStringLiteral("取消"));
    } else {
        m_clearButton->setText(QStringLiteral("清空记录"));
        m_clearButton->setChecked(false);
        m_backButton->setText(QStringLiteral("返回"));
    }
}

void RecordsPanel::refresh()
{
    m_bestLine->setPlainText(QStringLiteral("历史最高    %1 分").arg(m_data.highScore));
    m_bestLine->setPos((Stage::SceneWidth - m_bestLine->boundingRect().width()) / 2.0, 100);

    const Difficulty levels[3] = { Difficulty::Easy, Difficulty::Normal, Difficulty::Hard };
    for (int i = 0; i < 3; ++i) {
        const Difficulty level = levels[i];
        const QString key = DifficultyConfig::keyOf(level);
        const int best = m_data.highScoreByDiff.value(key, 0);
        m_diffLines.at(i)->setPlainText(
            QStringLiteral("%1    %2 分").arg(DifficultyConfig::displayNameOf(level)).arg(best));
        m_diffLines.at(i)->setPos(52, 126 + i * 22);
    }

    if (m_data.history.isEmpty()) {
        m_historyLines.first()->setPlainText(QStringLiteral("暂无记录，快去挑战吧！"));
        m_historyLines.first()->setFont(uiFont(10));
        for (int i = 1; i < m_historyLines.size(); ++i) {
            m_historyLines.at(i)->setPlainText(QString());
        }
        return;
    }

    for (int i = 0; i < m_historyLines.size(); ++i) {
        QGraphicsTextItem* line = m_historyLines.at(i);
        if (i >= m_data.history.size()) {
            line->setPlainText(QString());
            continue;
        }
        const RoundRecord& record = m_data.history.at(i);
        const Difficulty level = DifficultyConfig::fromKey(record.difficulty);
        line->setPlainText(QStringLiteral("%1.   %2 分      %3      %4")
                               .arg(i + 1, 2)
                               .arg(record.score, 3)
                               .arg(DifficultyConfig::displayNameOf(level))
                               .arg(formatTimestamp(record.timestamp)));
        line->setFont(uiFont(9));
    }
}