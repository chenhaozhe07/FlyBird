#ifndef FLYBIRD_GAMEOVEROVERLAY_H
#define FLYBIRD_GAMEOVEROVERLAY_H

#include <QColor>
#include <QGraphicsItemGroup>
#include <QString>

class QGraphicsPathItem;
class QGraphicsRectItem;
class QGraphicsTextItem;

// ============================================================================
// GameOverOverlay：结束界面覆盖层（SRS 4.4.3）
//
// 对应交接清单 B-06：原型用 `pixmap().cacheKey() == QPixmap("gameover.png").cacheKey()`
// 在场景里"翻找并删除图元"，换图/改文案/做国际化立刻失效。
//
// 正确做法就是本类：**界面元素由成员指针持有**，显示/隐藏只调 setVisible()，
// 文本内容由 showResult() 一次性刷新，不依赖任何"长得像什么"的匹配。
// ============================================================================

class GameOverOverlay : public QGraphicsItemGroup
{
public:
    explicit GameOverOverlay(QGraphicsItem* parent = nullptr);

    // 刷新并准备显示（不会自动 setVisible，由调用方控制）
    void showResult(int score, int highScore, bool newBest, const QString& difficultyName);
    void clearResult();

private:
    QGraphicsTextItem* addLine(qreal y, int pointSize, bool bold, const QColor& color);
    void center(QGraphicsTextItem* item, qreal y);

    QGraphicsRectItem* m_backdrop       = nullptr;
    QGraphicsPathItem* m_card           = nullptr;
    QGraphicsTextItem* m_title          = nullptr;
    QGraphicsTextItem* m_scoreLine      = nullptr;
    QGraphicsTextItem* m_bestLine       = nullptr;
    QGraphicsTextItem* m_newBestLine    = nullptr;
    QGraphicsTextItem* m_difficultyLine = nullptr;
    QGraphicsTextItem* m_hint           = nullptr;
};

#endif // FLYBIRD_GAMEOVEROVERLAY_H