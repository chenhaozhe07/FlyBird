#ifndef FLYBIRD_ABOUTPANEL_H
#define FLYBIRD_ABOUTPANEL_H

#include <QGraphicsObject>
#include <QList>
#include <QRectF>

class QGraphicsTextItem;
class UiButton;

// ============================================================================
// AboutPanel：主菜单「关于我们」→ 开发团队与项目角色分工
//
//   内容来源：陈昊哲-项目组_1_项目角色分配表.docx
//   6 名成员 / 5 类角色，逐条展示「角色 + 姓名 + 核心职责」。
//
//   与 SettingsPanel / RecordsPanel 保持同一套视觉语言：
//   半透明遮罩 + 米白圆角卡片 + UiButton 返回按钮，
//   并通过 setData(kUiItemDataKey) 纳入 isUiHit 防误触判定。
// ============================================================================

class AboutPanel : public QGraphicsObject
{
    Q_OBJECT

public:
    explicit AboutPanel(QGraphicsItem* parent = nullptr);

    QRectF boundingRect() const override;
    void paint(QPainter* painter, const QStyleOptionGraphicsItem* option,
               QWidget* widget) override;

    void open();
    void closePanel();

signals:
    void closed();

private:
    struct Entry {
        QGraphicsTextItem* header = nullptr;   // 角色 + 姓名
        QGraphicsTextItem* duty   = nullptr;   // 核心职责（自动换行）
    };

    qreal layoutEntries(int dutyPointSize, qreal gap);   // 返回条目区末尾 y

    QList<Entry>   m_entries;
    QList<QRectF>  m_entryRects;      // 条目的浅色背景，paint 时用
    QGraphicsTextItem* m_title    = nullptr;
    QGraphicsTextItem* m_subtitle = nullptr;
    QGraphicsTextItem* m_footer   = nullptr;
    UiButton*          m_backButton = nullptr;
};

#endif // FLYBIRD_ABOUTPANEL_H
