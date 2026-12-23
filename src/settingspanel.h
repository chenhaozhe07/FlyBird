#ifndef FLYBIRD_SETTINGSPANEL_H
#define FLYBIRD_SETTINGSPANEL_H

#include "difficulty.h"

#include <QGraphicsObject>
#include <QList>

class QGraphicsTextItem;
class UiButton;
class UiSlider;

// ============================================================================
// SettingsPanel：设置界面（SRS 4.4.4 / UC-008）
//
//   难度单选（简单 / 普通 / 困难）
//   音效开关
//   音量滑动条 0% ~ 100%
//   恢复默认 / 保存 / 返回
//
// 生效时机严格按 SRS 6.2.3：音量与静音立即生效，难度下一局生效。
// ============================================================================

class SettingsPanel : public QGraphicsObject
{
    Q_OBJECT

public:
    explicit SettingsPanel(QGraphicsItem* parent = nullptr);

    QRectF boundingRect() const override;
    void paint(QPainter* painter, const QStyleOptionGraphicsItem* option,
               QWidget* widget) override;

    // 打开时用当前设置初始化控件
    void open(Difficulty level, bool sfxEnabled, int volume);
    void closePanel();

signals:
    void saveRequested(Difficulty level, bool sfxEnabled, int volume);
    void canceled();

private:
    void syncUi();

    QGraphicsTextItem* m_title      = nullptr;
    QGraphicsTextItem* m_diffLabel  = nullptr;
    QGraphicsTextItem* m_sfxLabel   = nullptr;
    QGraphicsTextItem* m_volumeLabel = nullptr;

    QList<UiButton*> m_diffButtons;      // 0 简单 / 1 普通 / 2 困难
    UiButton*  m_sfxButton       = nullptr;
    UiButton*  m_defaultButton   = nullptr;
    UiButton*  m_saveButton      = nullptr;
    UiButton*  m_backButton      = nullptr;
    UiSlider*  m_volumeSlider    = nullptr;

    Difficulty m_level = Difficulty::Normal;
    bool       m_sfxEnabled = true;
};

#endif // FLYBIRD_SETTINGSPANEL_H