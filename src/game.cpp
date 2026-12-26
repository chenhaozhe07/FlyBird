#include "game.h"

#include "bird.h"
#include "aboutpanel.h"
#include "collisionresolver.h"
#include "overlaypanel.h"
#include "recordspanel.h"
#include "settingspanel.h"
#include "stageconstants.h"
#include "uiwidgets.h"

#include <QBrush>
#include <QDebug>
#include <QFocusEvent>
#include <QFont>
#include <QGraphicsPixmapItem>
#include <QGraphicsScene>
#include <QGraphicsTextItem>
#include <QIcon>
#include <QImage>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPixmap>
#include <QResizeEvent>
#include <QTimer>
#include <QDateTime>
#include <QtMath>

namespace {

constexpr int kRenderTimerIntervalMs = 16;      // ≈ 60 FPS；真实 dt 由 QElapsedTimer 测量

QFont uiFont(int pointSize, bool bold = false)
{
    QFont font;
    font.setPointSize(pointSize);
    font.setBold(bold);
    return font;
}

// 主菜单布局常量（逻辑坐标 400 x 600）
// 六个按钮从 y=280 起、每级 40px，最后一项底部 512；
// 下方 522 是操作提示、574 是版本号，互不重叠。
constexpr qreal kIdleButtonWidth  = 200.0;
constexpr qreal kIdleButtonHeight = 32.0;
constexpr qreal kIdleButtonGap    = 8.0;
constexpr qreal kIdleButtonFirstY = 280.0;
constexpr qreal kIdleBirdCenterY  = 215.0;   // 待机小鸟悬浮动画的中心高度
constexpr const char* kAppVersion = "V1.0";

} // namespace

Game::Game(QWidget* parent)
    : QGraphicsView(parent)
{
    // ---------------- 场景与视图 ----------------
    m_scene = new QGraphicsScene(this);
    setScene(m_scene);
    m_scene->setSceneRect(0, 0, Stage::SceneWidth, Stage::SceneHeight);

    setWindowTitle(QStringLiteral("桌面 FlyBird"));
    setWindowIcon(QIcon(QStringLiteral(":/assets/images/bluebird-upflap.png")));

    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setFrameShape(QFrame::NoFrame);
    setRenderHint(QPainter::Antialiasing, true);
    setRenderHint(QPainter::SmoothPixmapTransform, true);
    setBackgroundBrush(QColor(24, 28, 36));
    setMinimumSize(320, 480);
    resize(480, 720);   // SRS 4.2.1 建议的默认窗口尺寸

    /*
    m_scene->setBackgroundBrush(QBrush(
        QImage(QStringLiteral(":/assets/images/background-day.png"))
            .scaled(Stage::SceneWidth, Stage::SceneHeight,
                    Qt::IgnoreAspectRatio, Qt::SmoothTransformation)));
    */

    // 采用更合理的背景呈现方式
    QImage bgImg(QStringLiteral(":/assets/images/background-day.png"));
    qDebug() << "bgImg is null ?" << bgImg.isNull();
    auto* bgItem = new QGraphicsPixmapItem(QPixmap::fromImage(bgImg.scaled(Stage::SceneWidth, Stage::SceneHeight,
                                                                           Qt::IgnoreAspectRatio, Qt::SmoothTransformation)));
    bgItem->setZValue(-100);
    m_scene->addItem(bgItem);

    // ---------------- 滚动地面层（SRS 4.2.1 / D-08）----------------
    // 之前底部 40px 是"隐形地面"：鸟在 y=560 结束，但画面上看不到真正的边界。
    buildGround();


    // ---------------- 读取存档（含完整性校验与容错）----------------
    bool loadOk = false;
    QString loadError;
    m_saveData = m_save.load(&loadOk, &loadError);
    if (!loadOk) {
        qWarning() << "[Save]" << loadError;   // 失败不弹框、不崩溃，用默认数据继续
        m_saveNotice = QStringLiteral("存档异常，已重置为默认数据");
    }

    m_difficulty = DifficultyConfig::fromKey(m_saveData.settings.difficulty);
    m_config     = DifficultyConfig::forLevel(m_difficulty);

    m_score.setHighScore(m_saveData.highScore);
    for (Difficulty level : DifficultyConfig::allLevels()) {
        m_score.setHighScoreFor(level, m_saveData.highScoreByDiff.value(
            DifficultyConfig::keyOf(level), 0));
    }

    m_audio.setEnabled(m_saveData.settings.sfxEnabled);
    m_audio.setVolume(m_saveData.settings.volume);

    // ---------------- 小鸟 ----------------
    m_bird = new Bird();
    m_bird->setZValue(10);
    m_scene->addItem(m_bird);

    // ---------------- HUD ----------------
    m_hudStatus = new QGraphicsTextItem();
    m_hudStatus->setDefaultTextColor(Qt::white);
    m_hudStatus->setFont(uiFont(9));
    m_hudStatus->setZValue(50);
    m_scene->addItem(m_hudStatus);

    m_hudScore = new QGraphicsTextItem();
    m_hudScore->setDefaultTextColor(Qt::white);
    m_hudScore->setFont(uiFont(30, true));
    m_hudScore->setZValue(50);
    m_scene->addItem(m_hudScore);

    m_hudHint = new QGraphicsTextItem();
    m_hudHint->setDefaultTextColor(QColor(255, 255, 255, 230));
    m_hudHint->setFont(uiFont(10));
    m_hudHint->setZValue(50);
    m_scene->addItem(m_hudHint);

    // ---------------- HUD 辅助按钮（SRS 4.4.2：右上角半透明图标）----------------
    m_pauseButton = new UiButton(QString(), nullptr);
    m_pauseButton->setGlyph(UiButton::Glyph::Pause);
    m_pauseButton->setCompact(true);
    m_pauseButton->setSize(QSizeF(30, 30));
    m_pauseButton->setPos(Stage::SceneWidth - 38, 8);
    m_pauseButton->setZValue(60);
    m_scene->addItem(m_pauseButton);
    connect(m_pauseButton, &UiButton::clicked, this, &Game::togglePause);

    m_muteButton = new UiButton(QString(), nullptr);
    m_muteButton->setGlyph(UiButton::Glyph::SoundOn);
    m_muteButton->setCompact(true);
    m_muteButton->setSize(QSizeF(30, 30));
    m_muteButton->setPos(Stage::SceneWidth - 74, 8);
    m_muteButton->setZValue(60);
    m_scene->addItem(m_muteButton);
    connect(m_muteButton, &UiButton::clicked, this, [this]() {
        const bool enabled = !m_audio.isEnabled();
        m_audio.setEnabled(enabled);
        m_saveData.settings.sfxEnabled = enabled;
        saveNow();                       // SRS 6.2.3：音量/静音类设置即时生效并写盘
        refreshHud();
    });

    // ---------------- 主菜单（SRS 4.4.1：标题 / 待机小鸟 / 六个按钮 / 最高分 / 版本号）----------------
    m_idleTitle = new QGraphicsTextItem(QStringLiteral("桌面 FlyBird"));
    m_idleTitle->setFont(uiFont(26, true));
    m_idleTitle->setDefaultTextColor(QColor(255, 255, 255));
    m_idleTitle->setZValue(58);
    m_scene->addItem(m_idleTitle);

    m_idleBest = new QGraphicsTextItem();
    m_idleBest->setFont(uiFont(11));
    m_idleBest->setDefaultTextColor(QColor(240, 250, 255));
    m_idleBest->setZValue(58);
    m_scene->addItem(m_idleBest);

    // 存档异常等一次性提示（D-09：SRS 5.3 要求校验失败要提示，而不是只写日志）
    m_notice = new QGraphicsTextItem();
    m_notice->setFont(uiFont(9));
    m_notice->setDefaultTextColor(QColor(214, 74, 45));
    m_notice->setZValue(58);
    m_notice->setPlainText(m_saveNotice);
    m_notice->setVisible(!m_saveNotice.isEmpty());
    m_scene->addItem(m_notice);

    auto makeIdleButton = [this](const QString& text, int index) {
        auto* button = new UiButton(text, nullptr);
        button->setSize(QSizeF(kIdleButtonWidth, kIdleButtonHeight));
        button->setPos((Stage::SceneWidth - kIdleButtonWidth) / 2.0,
                       kIdleButtonFirstY + index * (kIdleButtonHeight + kIdleButtonGap));
        button->setZValue(60);
        m_scene->addItem(button);
        return button;
    };

    m_idleStart = makeIdleButton(QStringLiteral("开始游戏"), 0);
    m_idleStart->setChecked(true);      // 主视觉高亮（绿色）
    connect(m_idleStart, &UiButton::clicked, this, [this]() { startRound(); });

    m_idleRecords = makeIdleButton(QStringLiteral("查看得分记录"), 1);
    connect(m_idleRecords, &UiButton::clicked, this, [this]() {
        openRecords(PanelReturn::None);
    });

    m_idleSettings = makeIdleButton(QStringLiteral("游戏设置"), 2);
    connect(m_idleSettings, &UiButton::clicked, this, [this]() {
        openSettings(PanelReturn::None);
    });

    m_idleHelp = makeIdleButton(QStringLiteral("游戏帮助"), 3);
    connect(m_idleHelp, &UiButton::clicked, this, &Game::openHelp);

    m_idleAbout = makeIdleButton(QStringLiteral("关于我们"), 4);
    connect(m_idleAbout, &UiButton::clicked, this, &Game::openAbout);

    m_idleExit = makeIdleButton(QStringLiteral("退出游戏"), 5);
    connect(m_idleExit, &UiButton::clicked, this, [this]() { close(); });

    // 版本号（SRS 4.4.1：界面角落显示版本号）
    m_idleVersion = new QGraphicsTextItem(QString::fromLatin1(kAppVersion));
    m_idleVersion->setFont(uiFont(8));
    m_idleVersion->setDefaultTextColor(QColor(28, 88, 44, 220));
    m_idleVersion->setZValue(58);
    m_idleVersion->setPos(Stage::SceneWidth - 46, Stage::SceneHeight - 26);
    m_scene->addItem(m_idleVersion);

    // 待机小鸟上下悬浮动画（SRS 4.4.1：带上下悬浮待机动画的小鸟形象）
    m_idleTimer = new QTimer(this);
    m_idleTimer->setInterval(30);
    connect(m_idleTimer, &QTimer::timeout, this, [this]() {
        if (m_running) {
            return;
        }
        m_idleBobPhase += 0.09;
        m_bird->setY(kIdleBirdCenterY + 9.0 * qSin(m_idleBobPhase));
    });
    m_idleTimer->start();

    // ---------------- 暂停面板（UC-006：继续 / 设置 / 重新开始 / 返回主菜单）----------------
    m_pausePanel = new OverlayPanel();
    m_pausePanel->setCardRect(QRectF(55, 175, 290, 245));
    m_pausePanel->setTitle(QStringLiteral("已暂停"));
    m_pausePanel->setButtons(QStringList{ QStringLiteral("继续"), QStringLiteral("设置"),
                                          QStringLiteral("重新开始"), QStringLiteral("返回主菜单") });
    m_scene->addItem(m_pausePanel);
    connect(m_pausePanel, &OverlayPanel::buttonClicked, this, [this](int index) {
        switch (index) {
        case 0: setPaused(false); break;
        case 1: openSettings(PanelReturn::Paused); break;
        case 2:                                          // BUG-011：与其他入口共用同一冷却
            if (restartCoolingDown()) {
                break;
            }
            startRound();
            break;
        case 3: enterIdleState(); break;
        default: break;
        }
    });

    // ---------------- 结算面板（SRS 4.4.3：重新开始 / 查看得分记录 / 返回主菜单 / 退出）----------------
    m_overPanel = new OverlayPanel();
    m_overPanel->setCardRect(QRectF(36, 120, 328, 380));
    m_overPanel->setTitle(QStringLiteral("GAME OVER"));
    m_overPanel->setButtons(QStringList{ QStringLiteral("重新开始"), QStringLiteral("查看得分记录"),
                                         QStringLiteral("返回主菜单"), QStringLiteral("退出游戏") });
    m_scene->addItem(m_overPanel);
    connect(m_overPanel, &OverlayPanel::buttonClicked, this, [this](int index) {
        switch (index) {
        case 0:                                          // BUG-011：结算后冷却期内按钮同样拦截
            if (restartCoolingDown()) {
                break;
            }
            startRound();
            break;
        case 1: openRecords(PanelReturn::GameOver); break;
        case 2: enterIdleState(); break;
        case 3: close(); break;
        default: break;
        }
    });

    // ---------------- 游戏帮助（SRS 4.4.1、5.4：主菜单帮助入口 + 按键说明）----------------
    m_helpPanel = new OverlayPanel();
    m_helpPanel->setCardRect(QRectF(34, 110, 332, 360));
    m_helpPanel->setTitle(QStringLiteral("游戏帮助"));
    m_helpPanel->setLines(QStringList{
        QStringLiteral("玩法：控制小鸟穿过管道间隙，"),
        QStringLiteral("碰到管道或地面即结束本局"),
        QStringLiteral("跳跃：空格 / W / ↑ / 鼠标左键"),
        QStringLiteral("开始或重开：空格 / Enter"),
        QStringLiteral("暂停：P　　重开：R　　静音：M"),
        QStringLiteral("难度间隙：简单 200 / 普通 180 / 困难 150"),
        QStringLiteral("计分：每安全穿过一组管道 +1 分")
    });
    m_helpPanel->setButtons(QStringList{ QStringLiteral("返回") });
    m_scene->addItem(m_helpPanel);
    connect(m_helpPanel, &OverlayPanel::buttonClicked, this, [this](int index) {
        if (index == 0) {
            closeHelp();
        }
    });

    // ---------------- 设置面板 ----------------
    m_settingsPanel = new SettingsPanel();
    m_scene->addItem(m_settingsPanel);
    connect(m_settingsPanel, &SettingsPanel::saveRequested, this,
            [this](Difficulty level, bool sfx, int volume) {
        applySettings(level, sfx, volume);
        closePanels();
    });
    connect(m_settingsPanel, &SettingsPanel::canceled, this, &Game::closePanels);

    // ---------------- 得分记录面板 ----------------
    m_recordsPanel = new RecordsPanel();
    m_scene->addItem(m_recordsPanel);
    connect(m_recordsPanel, &RecordsPanel::clearRequested, this, [this]() {
        clearRecords();
        m_recordsPanel->open(m_saveData);     // 清空后刷新列表
    });
    connect(m_recordsPanel, &RecordsPanel::closed, this, &Game::closePanels);

    // ---------------- 关于我们 / 开发团队 ----------------
    m_aboutPanel = new AboutPanel();
    m_scene->addItem(m_aboutPanel);
    connect(m_aboutPanel, &AboutPanel::closed, this, &Game::closeAbout);

    connect(&m_score, &ScoreManager::scoreChanged,     this, &Game::refreshHud);
    connect(&m_score, &ScoreManager::highScoreChanged, this, &Game::refreshHud);

    // ---------------- 主循环 ----------------
    m_timer = new QTimer(this);
    m_timer->setInterval(kRenderTimerIntervalMs);
    connect(m_timer, &QTimer::timeout, this, &Game::tick);

    enterIdleState();
}

// ---------------------------------------------------------------------------
// 主循环：只做"按顺序调用"，不含任何玩法规则
// ---------------------------------------------------------------------------
void Game::tick()
{
    if (!m_running || m_paused || m_waitingTakeoff) {
        return;
    }

    // dt 用实测值，而不是假设定时器一定准时（窗口拖动、系统卡顿时定时器会漂移）
    qreal dt = m_clock.restart() / 1000.0;
    dt = qBound(1.0 / 120.0, dt, 1.0 / 20.0);   // 夹紧，防止巨大 dt 导致"一帧穿过管道"

    // 小鸟：用"以 60FPS 为基准的帧倍率"驱动，保持刘一霖原有物理参数不变
    m_bird->updatePosition(dt * 60.0);

    // 管道：推进 + 计分（返回值 = 本帧新穿过的组数）
    const int passed = m_pipes.advance(dt, m_bird->x());
    if (passed > 0) {
        m_score.addPassed(passed);
        m_audio.play(AudioManager::Sfx::Score);
    }

    // 地面：随游戏速度向左滚动，直观体现"前进"（SRS 4.2.1）
    scrollGround(dt);

    // 碰撞（管道 + 地面）
    const CollisionResolver::Result hit =
        CollisionResolver::check(m_bird, m_pipes.obstacles(), Stage::PlayableBottom);
    if (hit.type != CollisionResolver::HitType::None) {
        endRound();
    }
}

// ---------------------------------------------------------------------------
// 状态：待机（未开局）
// ---------------------------------------------------------------------------
void Game::enterIdleState()
{
    m_waitingTakeoff = false;
    m_timer->stop();
    m_running = false;
    m_paused  = false;
    m_panelReturn = PanelReturn::None;
    m_coolUntil = 0;//重置冷却

    m_pausePanel->hidePanel();
    m_overPanel->hidePanel();
    m_helpPanel->hidePanel();
    m_settingsPanel->closePanel();
    m_recordsPanel->closePanel();
    m_aboutPanel->closePanel();

    resetGround();                                  // 地面摆回原位
    m_pipes.clear();
    m_bird->reset();
    // 主菜单里小鸟居中悬浮；reset() 会把它放回 (BirdX, 300)，所以顺序不能反
    m_bird->setPos((Stage::SceneWidth - Stage::BirdWidth) / 2.0, kIdleBirdCenterY);
    if (m_idleTimer) {
        m_idleTimer->start();
    }
    m_score.beginRound();

    updateHintText(QStringLiteral("空格 / Enter 开始游戏"));
    centerItem(m_hudHint, 522);       // 主菜单里往上提一点，避免压在地面线上
    m_hudHint->setVisible(true);

    updateHudButtons();
    refreshHud();
}

// ---------------------------------------------------------------------------
// 状态：开局
// ---------------------------------------------------------------------------
void Game::startRound()
{
    m_pausePanel->hidePanel();
    m_overPanel->hidePanel();
    m_helpPanel->hidePanel();
    m_settingsPanel->closePanel();
    m_recordsPanel->closePanel();
    m_aboutPanel->closePanel();

    if (m_idleTimer) {
        m_idleTimer->stop();            // 主菜单的悬浮动画停掉
    }
    resetGround();

    // BUG-006：本局难度在这里"拍照"，管道、地面速度与结算全部用这份快照，
    // 局中改难度只影响下一局。
    m_roundDifficulty = m_difficulty;
    m_roundConfig     = m_config;

    m_pipes.reset(m_scene, m_roundConfig);   // 清旧管道 + 立即生成第一组
    m_bird->reset();                    // B-01：坐标与 velocity 一起复位
    m_score.beginRound();
    m_coolUntil = 0;
    m_running = true;
    m_paused  = false;
    m_waitingTakeoff = true;      // 新增
    m_panelReturn = PanelReturn::None;
    m_clock.start();
    m_timer->stop();              // 待飞态不跑主循环


    updateHintText(QStringLiteral("按 空格 / W / ↑ / 鼠标左键 起飞"));
    m_hudHint->setVisible(true);

    updateHudButtons();
    refreshHud();
}

// ---------------------------------------------------------------------------
// 状态：结算（冻结 → 音效 → 结算 → 落盘 → 显示）
// ---------------------------------------------------------------------------
void Game::endRound()
{
    if (!m_running) {
        return;
    }

    m_running = false;
    m_paused  = false;
    m_timer->stop();                                  // 1. 冻结世界
    m_audio.play(AudioManager::Sfx::Hit);             // 2. 反馈

    // BUG-006：结算一律用本局开局时的难度快照，
    // 即使玩家局中把难度改成困难，本局仍按开局的难度入账、入历史。
    const bool newBest = m_score.submitRound(m_roundDifficulty);   // 3. 结算

    SaveManager::recordRound(m_saveData, m_score.score(),
                             DifficultyConfig::keyOf(m_roundDifficulty));
    m_saveData.highScore          = m_score.highScore();
    m_saveData.settings.difficulty = DifficultyConfig::keyOf(m_difficulty);  // 设置里保留玩家最新选择
    saveNow();                                        // 4. 原子落盘

    // 5. 结算面板（SRS 4.4.3）
    QStringList lines;
    lines << QStringLiteral("本次得分    %1").arg(m_score.score());
    lines << QStringLiteral("历史最高    %1").arg(m_score.highScore());
    const int highlight = newBest ? lines.size() : -1;
    if (newBest) {
        lines << QStringLiteral("NEW BEST!");
    }
    lines << QStringLiteral("难度    %1").arg(m_roundConfig.displayName);

    m_overPanel->setHighlightLine(highlight, QColor(226, 148, 40));
    m_overPanel->setLines(lines);
    m_overPanel->showPanel();
    // 新增：游戏结束500ms冷却，防止刚撞完立刻空格跳过结算
    m_coolUntil = QDateTime::currentMSecsSinceEpoch() + 500;
    m_hudHint->setVisible(false);
    updateHudButtons();
    refreshHud();
}

// ---------------------------------------------------------------------------
// 暂停 / 继续
// ---------------------------------------------------------------------------
void Game::setPaused(bool paused)
{
    if (!m_running) {
        return;
    }
    m_paused = paused;

    if (m_paused) {
        m_timer->stop();
        m_pausePanel->showPanel();
        m_hudHint->setVisible(false);
    } else {
        m_pausePanel->hidePanel();
        if (!m_waitingTakeoff) {      // 待飞态恢复时不要启动定时器
            m_clock.start();
            m_timer->start();
        }
    }
    updateHudButtons();
    refreshHud();
}

void Game::togglePause()
{
    if (!m_running || m_waitingTakeoff || anyPanelVisible()) {
        return;
    }
    setPaused(!m_paused);
}

// ---------------------------------------------------------------------------
// 输入
// ---------------------------------------------------------------------------
void Game::keyPressEvent(QKeyEvent* event)
{
    // B-04：屏蔽操作系统的按键自动连发，否则长按空格会连续触发 flap
    if (event->isAutoRepeat()) {
        return;
    }

    // 帮助面板只认关闭键，避免空格穿透到背后直接开局
    if (m_helpPanel->isVisible()) {
        switch (event->key()) {
        case Qt::Key_Escape:
        case Qt::Key_Return:
        case Qt::Key_Enter:
        case Qt::Key_Space:
            closeHelp();
            return;
        default:
            return;
        }
    }

    // 「关于我们」面板同样只认关闭键，避免空格穿透到背后直接开局
    if (m_aboutPanel->isVisible()) {
        switch (event->key()) {
        case Qt::Key_Escape:
        case Qt::Key_Return:
        case Qt::Key_Enter:
        case Qt::Key_Space:
            closeAbout();
            return;
        default:
            return;
        }
    }

    // 面板打开时，只响应 Esc（避免空格"穿透"到背后的游戏）
    if (m_settingsPanel->isVisible() || m_recordsPanel->isVisible()) {
        if (event->key() == Qt::Key_Escape) {
            closePanels();
        }
        return;
    }

    switch (event->key()) {
    case Qt::Key_Return:   // 主键盘回车
    case Qt::Key_Enter:    // 小键盘回车
        // SRS 7.1.1：Enter 只在"初始界面 / 结束界面"开始或重开
        if (!m_running || m_overPanel->isVisible()) {
            handleJumpInput();
        }
        return;

    case Qt::Key_Space:
    case Qt::Key_W:
    case Qt::Key_Up:
        handleJumpInput();
        return;

    case Qt::Key_R:
        // 暂停界面也能快速重开（SRS 7.1.1：R 在"游戏结束 / 暂停"界面有效）
        if (!m_running || m_paused) {
            if (restartCoolingDown()) {      // BUG-011：与空格 / Enter / 按钮同一冷却规则
                return;
            }
            startRound();
        }
        return;


    case Qt::Key_P:
        if (m_paused) {
            setPaused(false);
        } else {
            togglePause();
        }
        return;

    case Qt::Key_S:
        // BUG-008 / BUG-010：按来源记录返回目标，暂停就回暂停、结算就回结算
        openSettings(currentReturnTarget());
        return;

    case Qt::Key_L:
        openRecords(currentReturnTarget());
        return;

    case Qt::Key_M: {
        const bool enabled = !m_audio.isEnabled();
        m_audio.setEnabled(enabled);
        m_saveData.settings.sfxEnabled = enabled;
        saveNow();
        refreshHud();
        return;
    }

    case Qt::Key_1:
        applyDifficulty(Difficulty::Easy);
        return;
    case Qt::Key_2:
        applyDifficulty(Difficulty::Normal);
        return;
    case Qt::Key_3:
        applyDifficulty(Difficulty::Hard);
        return;

    case Qt::Key_Escape:
        if (m_paused) {
            setPaused(false);            // 暂停 → 继续
        } else if (m_running) {
            setPaused(true);             // 运行 → 暂停
        } else if (m_overPanel->isVisible()) {
            enterIdleState();            // 结算 → 返回主菜单（原来直接 close()）
        } else {
            close();                     // 主界面 → 退出
        }
        return;


    default:
        QGraphicsView::keyPressEvent(event);
        return;
    }
}

void Game::mousePressEvent(QMouseEvent* event)
{
    if (event->button() != Qt::LeftButton) {
        QGraphicsView::mousePressEvent(event);
        return;
    }

    // BUG-012：窗口拉宽后左右留白（letterbox）不属于画布，点这里不该跳
    const QPointF scenePos = mapToScene(event->pos());
    if (!m_scene->sceneRect().contains(scenePos)) {
        QGraphicsView::mousePressEvent(event);
        return;
    }

    // 防误触（SRS 4.1.2 / UC-003）：点击落在界面控件或面板上时，不触发跳跃

    if (isUiHit(m_scene, scenePos)) {
        QGraphicsView::mousePressEvent(event);
        return;
    }

    handleJumpInput();
}

void Game::mouseDoubleClickEvent(QMouseEvent* event)
{
    // Qt 会把"双击的第二下"合成双击事件，默认实现不会转成 press，
    // 不转发就等于吞掉一次跳跃，表现为快速连点时灵时不灵。
    if (event->button() != Qt::LeftButton) {
        QGraphicsView::mouseDoubleClickEvent(event);
        return;
    }

    const QPointF scenePos = mapToScene(event->pos());
    if (!m_scene->sceneRect().contains(scenePos)) {      // BUG-012：留白同样不触发
        QGraphicsView::mouseDoubleClickEvent(event);
        return;
    }

    if (isUiHit(m_scene, scenePos)) {
        QGraphicsView::mouseDoubleClickEvent(event);
        return;
    }

    handleJumpInput();
    event->accept();
}

void Game::handleJumpInput()
{
    qint64 now = QDateTime::currentMSecsSinceEpoch();

    if (m_overPanel->isVisible())
    {
        if (now < m_coolUntil)
        {
            qDebug() << "block：gameover 冷却";
            return;
        }
        startRound();
        return;
    }

    if (m_paused
        || (m_settingsPanel != nullptr && m_settingsPanel->isVisible())
        || (m_recordsPanel != nullptr && m_recordsPanel->isVisible())
        || (m_helpPanel != nullptr && m_helpPanel->isVisible())
        || (m_aboutPanel != nullptr && m_aboutPanel->isVisible()))
    {
        qDebug() << "block：暂停 / 设置面板";
        return;
    }

    if (!m_running)
    {
        qDebug() << "待机，开始游戏";
        startRound();
        return;
    }

    // 待飞态：首次按键才正式激活重力与管道移动（SRS UC-002 备选流程）
    if (m_waitingTakeoff)
    {
        m_waitingTakeoff = false;
        m_clock.start();
        m_timer->start();
        updateHudButtons();     // BUG-009：起飞瞬间就要显示暂停按钮，而不是等下次刷新
    }

    qDebug() << "执行 flap";
    m_bird->flap();
    m_audio.play(AudioManager::Sfx::Flap);
    m_hudHint->setVisible(false);
}


// ---------------------------------------------------------------------------
// 设置 / 记录
// ---------------------------------------------------------------------------
void Game::openSettings(PanelReturn returnTo)
{
    if (m_settingsPanel->isVisible()) {
        return;
    }
    m_panelReturn = returnTo;
    m_timer->stop();
    m_pausePanel->hidePanel();
    m_overPanel->hidePanel();
    m_settingsPanel->open(m_difficulty, m_audio.isEnabled(), m_audio.volume());
    updateHudButtons();
}

void Game::openRecords(PanelReturn returnTo)
{
    if (m_recordsPanel->isVisible()) {
        return;
    }
    m_panelReturn = returnTo;
    m_timer->stop();
    m_pausePanel->hidePanel();
    m_overPanel->hidePanel();
    m_saveData.highScore = m_score.highScore();   // 与运行时内存状态保持一致
    m_recordsPanel->open(m_saveData);
    updateHudButtons();
}

void Game::closePanels()
{
    m_settingsPanel->closePanel();
    m_recordsPanel->closePanel();

    const PanelReturn target = m_panelReturn;
    m_panelReturn = PanelReturn::None;

    switch (target) {
    case PanelReturn::Playing:
        m_paused = false;
        m_clock.start();
        m_timer->start();
        break;
    case PanelReturn::Paused:
        m_paused = true;
        m_pausePanel->showPanel();
        break;
    case PanelReturn::GameOver:
        m_overPanel->showPanel();
        break;
    case PanelReturn::None:
    default:
        break;
    }
    updateHudButtons();
    refreshHud();
}

void Game::applySettings(Difficulty level, bool sfxEnabled, int volume)
{
    const bool difficultyChanged = (level != m_difficulty);

    m_difficulty = level;
    m_config     = DifficultyConfig::forLevel(level);

    m_audio.setEnabled(sfxEnabled);      // 音量类设置立即生效（SRS 6.2.3）
    m_audio.setVolume(volume);

    m_saveData.settings.difficulty  = DifficultyConfig::keyOf(level);
    m_saveData.settings.sfxEnabled  = sfxEnabled;
    m_saveData.settings.volume      = volume;
    saveNow();

    if (difficultyChanged && m_running) {
        updateHintText(QStringLiteral("难度已改为「%1」，下一局生效").arg(m_config.displayName));
        m_hudHint->setVisible(true);
    }
    refreshHud();
}

void Game::applyDifficulty(Difficulty level)
{
    if (m_difficulty == level) {
        return;
    }
    m_difficulty = level;
    m_config     = DifficultyConfig::forLevel(level);

    m_saveData.settings.difficulty = DifficultyConfig::keyOf(level);
    saveNow();

    if (m_running) {
        // SRS 6.2：难度在"下一局"生效，避免局中管道间距突变
        updateHintText(QStringLiteral("已切换为「%1」，下一局生效").arg(m_config.displayName));
        m_hudHint->setVisible(true);
    }
    refreshHud();
}

void Game::clearRecords()
{
    m_saveData.history.clear();
    m_saveData.highScore = 0;
    m_saveData.highScoreByDiff.clear();
    // BUG-007：只清历史与最高分，本局正在累计的分数保持不动
    m_score.clearHistory();
    saveNow();
    refreshHud();
}

// ---------------------------------------------------------------------------
// HUD
// ---------------------------------------------------------------------------
void Game::refreshHud()
{
    m_hudScore->setPlainText(QString::number(m_score.score()));
    centerItem(m_hudScore, 26);   // 居中大分数；左上角留给难度/最高分状态行
    m_hudScore->setVisible(m_running && !m_paused);

    QString status = QStringLiteral("难度 %1    最高 %2").arg(displayConfig().displayName)
                                                          .arg(m_score.highScore());
    if (!m_audio.isEnabled()) {
        status += QStringLiteral("    静音");
    }
    m_hudStatus->setPlainText(status);
    m_hudStatus->setPos(10, 8);
    // 主菜单已有独立的最高分摘要，避免左上角重复显示（SRS 4.4.1）
    m_hudStatus->setVisible(m_running || m_paused || m_overPanel->isVisible());

    m_muteButton->setGlyph(m_audio.isEnabled() ? UiButton::Glyph::SoundOn
                                               : UiButton::Glyph::SoundOff);

    // 主菜单文案：标题居中、最高分摘要、存档异常提示（SRS 4.4.1 / 5.3）
    centerItem(m_idleTitle, 52);
    m_idleBest->setPlainText(QStringLiteral("最高分 %1　·　难度 %2")
                                 .arg(m_score.highScore())
                                 .arg(displayConfig().displayName));
    centerItem(m_idleBest, 104);
    if (!m_saveNotice.isEmpty()) {
        m_notice->setPlainText(m_saveNotice);
        centerItem(m_notice, 132);
    }

    updateHudButtons();
}

void Game::updateHudButtons()
{
    const bool panelsOpen = anyPanelVisible();

    m_pauseButton->setVisible(m_running && !m_waitingTakeoff && !panelsOpen && !m_overPanel->isVisible());
    m_pauseButton->setGlyph(m_paused ? UiButton::Glyph::Play : UiButton::Glyph::Pause);

    m_muteButton->setVisible(!panelsOpen);

    updateIdleVisibility();
}

void Game::updateIdleVisibility()
{
    // 主菜单元素只在"待机且没有任何面板打开"时出现
    const bool idle = !m_running && !m_overPanel->isVisible() && !anyPanelVisible();

    m_idleTitle->setVisible(idle);
    m_idleBest->setVisible(idle);
    m_idleVersion->setVisible(idle);
    m_notice->setVisible(idle && !m_saveNotice.isEmpty());

    m_idleStart->setVisible(idle);
    m_idleRecords->setVisible(idle);
    m_idleSettings->setVisible(idle);
    m_idleHelp->setVisible(idle);
    m_idleAbout->setVisible(idle);
    m_idleExit->setVisible(idle);
}

// ---------------------------------------------------------------------------
// 地面层：两张同宽贴图并排，滚动到左边界外就整体平移一轮，实现无缝循环
// ---------------------------------------------------------------------------
void Game::buildGround()
{
    QPixmap ground(QStringLiteral(":/assets/images/ground.png"));
    if (ground.isNull()) {
        qWarning() << "[Ground] ground.png 资源缺失，地面层不绘制";
        return;
    }
    const QPixmap tile = ground.scaled(Stage::SceneWidth, Stage::GroundHeight,
                                       Qt::IgnoreAspectRatio, Qt::SmoothTransformation);

    // ZValue 高于小鸟(10)：鸟落地时被地面挡住，视觉上"陷进地面"
    m_ground1 = new QGraphicsPixmapItem(tile);
    m_ground1->setZValue(20);
    m_ground1->setPos(0, Stage::PlayableBottom);
    m_scene->addItem(m_ground1);

    m_ground2 = new QGraphicsPixmapItem(tile);
    m_ground2->setZValue(20);
    m_ground2->setPos(Stage::SceneWidth, Stage::PlayableBottom);
    m_scene->addItem(m_ground2);
}

void Game::resetGround()
{
    if (m_ground1) {
        m_ground1->setPos(0, Stage::PlayableBottom);
    }
    if (m_ground2) {
        m_ground2->setPos(Stage::SceneWidth, Stage::PlayableBottom);
    }
}

void Game::scrollGround(qreal dtSeconds)
{
    if (!m_ground1 || !m_ground2) {
        return;
    }
    // BUG-006：地面滚动速度跟随本局难度快照，局中改难度不会让地面突然变速
    const qreal speed = m_roundConfig.speedPxPerSec * dtSeconds;
    qreal x1 = m_ground1->x() - speed;
    qreal x2 = m_ground2->x() - speed;

    if (x1 <= -Stage::SceneWidth) {
        x1 += Stage::SceneWidth * 2.0;
    }
    if (x2 <= -Stage::SceneWidth) {
        x2 += Stage::SceneWidth * 2.0;
    }
    m_ground1->setX(x1);
    m_ground2->setX(x2);
}

// ---------------------------------------------------------------------------
// 游戏帮助面板（仅主菜单入口）
// ---------------------------------------------------------------------------
void Game::openHelp()
{
    if (m_helpPanel->isVisible()) {
        return;
    }
    m_helpPanel->showPanel();
    updateHudButtons();
}

void Game::closeHelp()
{
    m_helpPanel->hidePanel();
    updateHudButtons();
    refreshHud();
}

// ---------------------------------------------------------------------------
// 关于我们 / 开发团队面板（仅主菜单入口）
// ---------------------------------------------------------------------------
void Game::openAbout()
{
    if (m_aboutPanel->isVisible()) {
        return;
    }
    m_aboutPanel->open();
    updateHudButtons();      // 借 anyPanelVisible 收起主菜单元素
}

void Game::closeAbout()
{
    m_aboutPanel->closePanel();
    updateHudButtons();
    refreshHud();
}

void Game::centerItem(QGraphicsTextItem* item, qreal y)
{
    if (!item) {
        return;
    }
    const qreal x = (Stage::SceneWidth - item->boundingRect().width()) / 2.0;
    item->setPos(x, y);
}

void Game::updateHintText(const QString& text)
{
    m_hudHint->setPlainText(text);
    centerItem(m_hudHint, Stage::SceneHeight - 56);
}

bool Game::anyPanelVisible() const
{
    return m_settingsPanel->isVisible() || m_recordsPanel->isVisible()
        || m_pausePanel->isVisible() || m_overPanel->isVisible()
        || (m_helpPanel != nullptr && m_helpPanel->isVisible())
        || (m_aboutPanel != nullptr && m_aboutPanel->isVisible());
}

// 关闭设置 / 记录面板后回到哪儿：结算优先，其次暂停，再次游戏中，最后主菜单。
// BUG-008：暂停状态下按 S/L 曾把 returnTo 记成 Playing，导致关面板后游戏自己跑起来。
// BUG-010：结算状态下按 S/L 曾记成 None，导致关面板后结算页消失、回到一个"半待机"画面。
Game::PanelReturn Game::currentReturnTarget() const
{
    if (m_overPanel->isVisible()) {
        return PanelReturn::GameOver;
    }
    if (m_paused) {
        return PanelReturn::Paused;
    }
    if (m_running) {
        return PanelReturn::Playing;
    }
    return PanelReturn::None;
}

// BUG-011：结算后 500ms 冷却，所有重开入口（空格 / Enter / R / 鼠标 / 面板按钮）统一判断
bool Game::restartCoolingDown() const
{
    return QDateTime::currentMSecsSinceEpoch() < m_coolUntil;
}

// BUG-006：局中（含结算画面）显示本局快照难度，回到主菜单才显示玩家最新选择
const DifficultyConfig& Game::displayConfig() const
{
    const bool usingRound = m_running || m_overPanel->isVisible();
    return usingRound ? m_roundConfig : m_config;
}

void Game::saveNow()
{
    QString error;
    if (!m_save.save(m_saveData, &error)) {
        qWarning() << "[Save]" << error;   // 失败只告警，不影响游戏
    }
}

// ---------------------------------------------------------------------------
// 视图：等比缩放（SRS 4.2.1），逻辑坐标与显示像素解耦
// ---------------------------------------------------------------------------
void Game::resizeEvent(QResizeEvent* event)
{
    QGraphicsView::resizeEvent(event);
    fitInView(m_scene->sceneRect(), Qt::KeepAspectRatio);
}

// ---------------------------------------------------------------------------
// SRS 5.2：游戏进行中窗口失去焦点 → 自动暂停，防止切回来时小鸟已坠毁
// ---------------------------------------------------------------------------
void Game::focusOutEvent(QFocusEvent* event)
{
    QGraphicsView::focusOutEvent(event);
    if (m_running && !m_paused && !m_waitingTakeoff && !anyPanelVisible()) {
        setPaused(true);
    }
}