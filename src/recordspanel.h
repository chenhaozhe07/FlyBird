#ifndef FLYBIRD_RECORDSPANEL_H
#define FLYBIRD_RECORDSPANEL_H

#include "savemanager.h"

#include <QGraphicsObject>

class QGraphicsTextItem;
class UiButton;

// ============================================================================
// RecordsPanel：得分记录界面（SRS 4.4.4 / UC-007）
//
//   历史最高分
//   按难度分列的最佳记录（简单 / 普通 / 困难）
//   最近 5~10 局历史（分数、难度、时间）
//   清空记录（二次确认）/ 返回
//
// 无记录时显示"暂无记录，快去挑战吧！"。
// ============================================================================

class RecordsPanel : public QGraphicsObject
{
    Q_OBJECT

public:
    explicit RecordsPanel(QGraphicsItem* parent = nullptr);

    QRectF boundingRect() const override;
    void paint(QPainter* painter, const QStyleOptionGraphicsItem* option,
               QWidget* widget) override;

    void open(const SaveData& data);
    void closePanel();

signals:
    void clearRequested();    // 已经过二次确认
    void closed();

private:
    void refresh();
    void updateButtons();

    SaveData m_data;
    bool     m_confirming = false;

    QGraphicsTextItem* m_title = nullptr;
    QGraphicsTextItem* m_bestLine = nullptr;
    QList<QGraphicsTextItem*> m_diffLines;
    QGraphicsTextItem* m_historyLabel = nullptr;
    QList<QGraphicsTextItem*> m_historyLines;

    UiButton* m_clearButton = nullptr;
    UiButton* m_backButton = nullptr;
};

#endif // FLYBIRD_RECORDSPANEL_H