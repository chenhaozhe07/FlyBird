#include "gameoveroverlay.h"
#include "stageconstants.h"

#include <QBrush>
#include <QFont>
#include <QGraphicsPathItem>
#include <QGraphicsRectItem>
#include <QGraphicsTextItem>
#include <QPainterPath>
#include <QPen>

GameOverOverlay::GameOverOverlay(QGraphicsItem* parent)
    : QGraphicsItemGroup(parent)
{
    // --- 1. 半透明遮罩：冻结的终局画面仍隐约可见（SRS 4.4.3）-----------------
    m_backdrop = new QGraphicsRectItem(0, 0, Stage::SceneWidth, Stage::SceneHeight);
    m_backdrop->setBrush(QColor(0, 0, 0, 150));
    m_backdrop->setPen(Qt::NoPen);
    addToGroup(m_backdrop);

    // --- 2. 结算卡片 ---------------------------------------------------------
    QPainterPath cardPath;
    cardPath.addRoundedRect(QRectF(44, 132, 312, 316), 16, 16);
    m_card = new QGraphicsPathItem(cardPath);
    m_card->setBrush(QColor(255, 250, 240, 250));
    m_card->setPen(QPen(QColor(90, 78, 60), 2));
    addToGroup(m_card);

    // --- 3. 文本行（y 为初值，showResult 里按实际宽度重新居中）----------------
    m_title = addLine(160, 26, true, QColor(214, 74, 45));
    m_title->setPlainText(QStringLiteral("GAME OVER"));

    m_scoreLine      = addLine(224, 16, false, QColor(55, 55, 55));
    m_bestLine       = addLine(262, 14, false, QColor(90, 90, 90));
    m_newBestLine    = addLine(298, 13, true,  QColor(226, 148, 40));
    m_difficultyLine = addLine(328, 11, false, QColor(120, 120, 120));
    m_hint           = addLine(380, 10, false, QColor(70, 70, 70));

    m_hint->setPlainText(QStringLiteral("空格 / R 重新开始      Esc 退出"));

    // 覆盖在所有游戏元素之上
    setZValue(100);
    setVisible(false);
}

QGraphicsTextItem* GameOverOverlay::addLine(qreal y, int pointSize, bool bold, const QColor& color)
{
    auto* item = new QGraphicsTextItem();

    QFont font;
    font.setPointSize(pointSize);
    font.setBold(bold);
    item->setFont(font);
    item->setDefaultTextColor(color);

    addToGroup(item);
    item->setPos(0, y);
    return item;
}

void GameOverOverlay::center(QGraphicsTextItem* item, qreal y)
{
    if (!item) {
        return;
    }
    const qreal x = (Stage::SceneWidth - item->boundingRect().width()) / 2.0;
    item->setPos(x, y);
}

void GameOverOverlay::showResult(int score, int highScore, bool newBest,
                                 const QString& difficultyName)
{
    m_scoreLine->setPlainText(QStringLiteral("本次得分    %1").arg(score));
    m_bestLine->setPlainText(QStringLiteral("历史最高    %1").arg(highScore));
    m_newBestLine->setPlainText(newBest ? QStringLiteral("NEW BEST!") : QString());
    m_difficultyLine->setPlainText(QStringLiteral("难度：%1").arg(difficultyName));

    // 文字内容变了，宽度也变了，必须重新居中
    center(m_title, 160);
    center(m_scoreLine, 226);
    center(m_bestLine, 262);
    center(m_newBestLine, 298);
    center(m_difficultyLine, 328);
    center(m_hint, 380);
}

void GameOverOverlay::clearResult()
{
    m_newBestLine->setPlainText(QString());
    setVisible(false);
}