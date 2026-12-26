#ifndef GAME_H
#define GAME_H

#include <QElapsedTimer>
#include <QGraphicsView>

#include "audiomanager.h"
#include "difficulty.h"
#include "pipemanager.h"
#include "savemanager.h"
#include "scoremanager.h"

class QGraphicsScene;
class QGraphicsTextItem;
class QGraphicsPixmapItem;
class QKeyEvent;
class QMouseEvent;
class QResizeEvent;
class QFocusEvent;
class QTimer;
class Bird;
class OverlayPanel;
class SettingsPanel;
class RecordsPanel;
class AboutPanel;
class UiButton;

// ============================================================================
// Game：视图 + 状态调度
//
// 玩法规则全部在 modules/ 里：
//   管道 → PipeManager / PipePair      碰撞 → CollisionResolver
//   计分 → ScoreManager                存档 → SaveManager
//   难度 → DifficultyConfig            音效 → AudioManager
//
// 界面状态与 SRS 7.1 状态机对齐：
//     待机 ──开始──> 游戏中 ──碰撞──> 结算
//       │             │  ↑            │
//       │             ↓  │            ↓
//       │           暂停 ─┴────────> 主菜单
//       └──设置/记录──> 覆盖面板（关闭后回到来源状态）
// ============================================================================

class Game : public QGraphicsView
{
    Q_OBJECT

public:
    explicit Game(QWidget* parent = nullptr);

protected:
    void keyPressEvent(QKeyEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void focusOutEvent(QFocusEvent* event) override;

private slots:
    void tick();
    void refreshHud();

private:
    // --- 状态流转 ---
    void enterIdleState();
    void startRound();
    void endRound();
    void setPaused(bool paused);
    void togglePause();

    // --- 输入 ---
    void handleJumpInput();

    // --- 设置 / 记录 ---
    enum class PanelReturn { None, Playing, Paused, GameOver };

    void openSettings(PanelReturn returnTo);
    void openRecords(PanelReturn returnTo);
    void closePanels();
    void applySettings(Difficulty level, bool sfxEnabled, int volume);
    void clearRecords();
    void applyDifficulty(Difficulty level);

    // --- 工具 ---
    void centerItem(QGraphicsTextItem* item, qreal y);
    void updateHintText(const QString& text);
    void updateHudButtons();
    void updateIdleVisibility();          // 主菜单元素（标题/按钮/版本号）显隐
    bool anyPanelVisible() const;
    void saveNow();

    // 关闭设置 / 记录面板后应回到哪个界面（BUG-008 / BUG-010）
    PanelReturn currentReturnTarget() const;
    // 结算后 500ms 冷却：空格 / R / 按钮等所有重开入口统一拦截（BUG-011）
    bool restartCoolingDown() const;
    // 当前该显示的难度配置：局中用本局快照，局外用玩家最新选择（BUG-006）
    const DifficultyConfig& displayConfig() const;

    // --- 场景层 ---
    void buildGround();                   // 创建滚动地面层（D-08 / BUG-003）
    void scrollGround(qreal dtSeconds);   // 每帧左移并循环
    void resetGround();                   // 回到待机/开局时把地面摆回原位
    void openHelp();                      // 主菜单“游戏帮助”（SRS 4.4.1、5.4）
    void closeHelp();
    void openAbout();                     // 主菜单“关于我们”：开发团队与角色分工
    void closeAbout();

    // --- 视图与图元 ---
    QGraphicsScene*    m_scene = nullptr;
    Bird*              m_bird  = nullptr;
    QGraphicsTextItem* m_hudScore  = nullptr;
    QGraphicsTextItem* m_hudStatus = nullptr;
    QGraphicsTextItem* m_hudHint   = nullptr;

    // --- 滚动地面层（SRS 4.2.1）---
    QGraphicsPixmapItem* m_ground1 = nullptr;
    QGraphicsPixmapItem* m_ground2 = nullptr;

    // --- 主菜单（SRS 4.4.1：标题 / 六个按钮 / 最高分 / 版本号）---
    QGraphicsTextItem* m_idleTitle   = nullptr;
    QGraphicsTextItem* m_idleBest    = nullptr;
    QGraphicsTextItem* m_idleVersion = nullptr;
    QGraphicsTextItem* m_notice      = nullptr;   // 存档异常等一次性提示（D-09）
    QTimer*            m_idleTimer   = nullptr;   // 待机小鸟上下悬浮动画
    qreal              m_idleBobPhase = 0.0;
    QString            m_saveNotice;

    UiButton* m_idleStart    = nullptr;
    UiButton* m_idleSettings = nullptr;
    UiButton* m_idleRecords  = nullptr;
    UiButton* m_idleHelp     = nullptr;
    UiButton* m_idleAbout    = nullptr;
    UiButton* m_idleExit     = nullptr;

    UiButton* m_pauseButton  = nullptr;
    UiButton* m_muteButton   = nullptr;

    OverlayPanel*  m_pausePanel    = nullptr;
    OverlayPanel*  m_overPanel     = nullptr;
    OverlayPanel*  m_helpPanel     = nullptr;
    SettingsPanel* m_settingsPanel = nullptr;
    RecordsPanel*  m_recordsPanel  = nullptr;
    AboutPanel*    m_aboutPanel    = nullptr;

    // --- 循环 ---
    QTimer*       m_timer = nullptr;
    QElapsedTimer m_clock;

    PipeManager  m_pipes;
    ScoreManager m_score;
    SaveManager  m_save;
    AudioManager m_audio;
    SaveData     m_saveData;

    Difficulty       m_difficulty = Difficulty::Normal;   // 玩家最新选择（下一局生效）
    DifficultyConfig m_config;
    // 本局开局时锁定的难度快照（BUG-006）：局中改难度不影响本局结算、地面速度与 HUD
    Difficulty       m_roundDifficulty = Difficulty::Normal;
    DifficultyConfig m_roundConfig;
    PanelReturn      m_panelReturn = PanelReturn::None;

    bool m_running = false;
    bool m_paused  = false;
    bool m_waitingTakeoff = false;   // 待飞态：已开局但未首次起飞
    qreal m_endRoundCooldown = 0;  // 新增：结束冷却，单位毫秒
    qint64 m_coolUntil = 0;
};

#endif // GAME_H