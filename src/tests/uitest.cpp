#ifndef FLYBIRD_UITEST_SCREENSHOT_DIR
#define FLYBIRD_UITEST_SCREENSHOT_DIR ""
#endif

// ============================================================================
// uitest.cpp —— 界面与交互的自动化回归（无人工点击）
//
// 覆盖 SRS 中"只能靠操作验证"的条款：
//   §4.1.2  点击界面控件不触发跳跃（防误触）
//   §4.4.2  HUD 图标按钮（暂停 / 静音）
//   §4.4.3  结算界面四个操作按钮
//   §4.4.4  设置界面（难度单选 / 音效开关 / 音量滑动条 / 恢复默认 / 保存 / 返回）
//   §4.4.4  得分记录界面（历史最高 / 分难度最佳 / 最近对局 / 清空二次确认）
//   UC-006  暂停界面（继续 / 设置 / 重新开始 / 返回主菜单）
//   §5.2    窗口失焦自动暂停
//
// 用法：
//     ./uitest              只跑断言
//     ./uitest <截图目录>    另外把各界面渲染成 PNG（用于报告/回归对比）
// 返回码 0 = 全部通过。
// ============================================================================

#include <QApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QLibraryInfo>
#include <QFocusEvent>
#include <QGraphicsItem>
#include <QGraphicsPixmapItem>
#include <QGraphicsScene>
#include <QGraphicsTextItem>
#include <QImage>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QThread>
#include <QDebug>

#include "game.h"
#include "savemanager.h"
#include "uiwidgets.h"

// ---------------------------------------------------------------------------
// 无界面运行：如果当前 Qt 带 offscreen 平台插件就用它（macOS/Linux/Windows 的
// Qt 6 都自带），这样在 CI 或没有显示环境的机器上测试也能跑。
// 万一没有这个插件，就退回默认平台（有桌面环境时仍可运行，只是会短暂弹窗口）。
// 用户显式设置了 QT_QPA_PLATFORM 时一律尊重用户。
// ---------------------------------------------------------------------------
static void enableOffscreenIfAvailable()
{
    if (!qEnvironmentVariableIsEmpty("QT_QPA_PLATFORM")) {
        return;
    }
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    const QString pluginsDir = QLibraryInfo::path(QLibraryInfo::PluginsPath);
#else
    const QString pluginsDir = QLibraryInfo::location(QLibraryInfo::PluginsPath);
#endif
    const QString platformsDir = pluginsDir + QStringLiteral("/platforms/");
    const bool hasPlugin = QFile::exists(platformsDir + QStringLiteral("qoffscreen.dll"))
                        || QFile::exists(platformsDir + QStringLiteral("libqoffscreen.dylib"))
                        || QFile::exists(platformsDir + QStringLiteral("libqoffscreen.so"));
    if (hasPlugin) {
        qputenv("QT_QPA_PLATFORM", QByteArrayLiteral("offscreen"));
    }
}

static int g_pass = 0;
static int g_fail = 0;
static QString g_shotDir;

// 临时调试：GUI 子系统下 stderr 不可用，用环境变量把日志落到文件
#include <QTextStream>
static QFile g_debugLog;
static void debugLogHandler(QtMsgType, const QMessageLogContext&, const QString& msg)
{
    if (!g_debugLog.isOpen()) {
        return;
    }
    QTextStream ts(&g_debugLog);
    ts << msg << "\n";
    ts.flush();
}

static void check(bool ok, const QString& what, const QString& extra = QString())
{
    if (ok) {
        ++g_pass;
        qInfo().noquote() << "  PASS   " << what;
    } else {
        ++g_fail;
        qWarning().noquote() << "  FAIL   " << what
                             << (extra.isEmpty() ? QString() : QStringLiteral("   <- ") + extra);
    }
}

static void section(const QString& title)
{
    qInfo().noquote() << "\n===" << title << "===";
}

static void pump(int ms)
{
    QElapsedTimer t;
    t.start();
    while (t.elapsed() < ms) {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 5);
        QThread::msleep(4);
    }
}

static void press(Game* game, int key)
{
    QKeyEvent event(QEvent::KeyPress, key, Qt::NoModifier);
    QCoreApplication::sendEvent(game, &event);
}

static QStringList visibleTexts(Game* game)
{
    QStringList out;
    for (QGraphicsItem* item : game->scene()->items()) {
        if (auto* text = qgraphicsitem_cast<QGraphicsTextItem*>(item)) {
            if (text->isVisible() && !text->toPlainText().trimmed().isEmpty()) {
                out << text->toPlainText().trimmed();
            }
        }
    }
    return out;
}

static bool hasText(Game* game, const QString& needle)
{
    for (const QString& text : visibleTexts(game)) {
        if (text.contains(needle)) {
            return true;
        }
    }
    return false;
}

static UiButton* findButton(Game* game, const QString& text)
{
    for (QGraphicsItem* item : game->scene()->items()) {
        if (auto* button = dynamic_cast<UiButton*>(item)) {
            if (button->isVisible() && button->text() == text) {
                return button;
            }
        }
    }
    return nullptr;
}

// 注意：QGraphicsView 的事件过滤器装在 viewport 上，所以必须发给 viewport
static void clickWidget(QWidget* target, const QPoint& pos)
{
    QMouseEvent pressEvent(QEvent::MouseButtonPress, QPointF(pos),
                           target->mapToGlobal(QPointF(pos)),
                           Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
    QApplication::sendEvent(target, &pressEvent);

    QMouseEvent releaseEvent(QEvent::MouseButtonRelease, QPointF(pos),
                             target->mapToGlobal(QPointF(pos)),
                             Qt::LeftButton, Qt::NoButton, Qt::NoModifier);
    QApplication::sendEvent(target, &releaseEvent);
}

static bool clickButton(Game* game, const QString& text)
{
    UiButton* button = findButton(game, text);
    if (!button) {
        return false;
    }
    const QPoint pos = game->mapFromScene(button->sceneBoundingRect().center());
    clickWidget(game->viewport(), pos);
    pump(60);
    return true;
}

// HUD 图标按钮：无文字，按场景坐标定位（暂停按钮固定在右上角 362,8）
static UiButton* findHudButton(Game* game, qreal x, qreal y)
{
    for (QGraphicsItem* item : game->scene()->items()) {
        if (auto* button = dynamic_cast<UiButton*>(item)) {
            if (button->text().isEmpty()
                && qAbs(button->pos().x() - x) < 0.5
                && qAbs(button->pos().y() - y) < 0.5) {
                return button;
            }
        }
    }
    return nullptr;
}

// 进入"已起飞的进行中"状态：停在结算页则等 BUG-011 的冷却后重开，停在待飞态则起飞一次
static void ensureRunning(Game* game)
{
    for (int i = 0; i < 6; ++i) {
        const bool over    = hasText(game, QStringLiteral("GAME OVER"));
        const bool waiting = hasText(game, QStringLiteral("起飞"));
        if (!over && !waiting) {
            break;
        }
        press(game, Qt::Key_Space);
        pump(200);
    }
}

static QGraphicsPixmapItem* birdItem(Game* game)
{
    for (QGraphicsItem* item : game->scene()->items()) {
        if (item->type() == 7 && item->zValue() > 5 && item->zValue() < 20) {
            return static_cast<QGraphicsPixmapItem*>(item);
        }
    }
    return nullptr;
}

static UiSlider* findSlider(Game* game)
{
    for (QGraphicsItem* item : game->scene()->items()) {
        if (auto* slider = dynamic_cast<UiSlider*>(item)) {
            return slider;
        }
    }
    return nullptr;
}

static void snap(Game* game, const QString& name)
{
    if (g_shotDir.isEmpty()) {
        return;
    }
    QImage image(400, 600, QImage::Format_ARGB32);
    image.fill(Qt::black);
    {
        QPainter painter(&image);
        game->scene()->render(&painter, QRectF(0, 0, 400, 600), game->scene()->sceneRect());
    }
    image.save(QDir(g_shotDir).filePath(name));
}

int main(int argc, char** argv)
{
    enableOffscreenIfAvailable();

    if (!qEnvironmentVariableIsEmpty("FLYBIRD_UITEST_LOG")) {
        g_debugLog.setFileName(qEnvironmentVariable("FLYBIRD_UITEST_LOG"));
        if (g_debugLog.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
            qInstallMessageHandler(debugLogHandler);
        }
    }

    QApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("HUST-CS"));
    QCoreApplication::setApplicationName(QStringLiteral("FlyBirdUiTest"));

    if (argc > 1) {
        g_shotDir = QString::fromLocal8Bit(argv[1]);
    }

    QFile::remove(SaveManager::defaultFilePath());

    // 预置两条历史记录：便于验证记录列表与"清空二次确认"
    {
        SaveManager seed;
        SaveData data = seed.load();
        SaveManager::recordRound(data, 7, QStringLiteral("normal"));
        SaveManager::recordRound(data, 4, QStringLiteral("easy"));
        data.highScore = 7;
        QString error;
        seed.save(data, &error);
    }

    Game game;
    game.resize(480, 720);
    game.show();
    pump(400);

    qInfo().noquote() << "FlyBird 界面自测开始";

    section(QStringLiteral("1. 待机界面（SRS 4.4.1 主菜单）"));
    check(hasText(&game, QStringLiteral("桌面 FlyBird")), QStringLiteral("显示游戏标题"));
    check(hasText(&game, QStringLiteral("开始游戏")), QStringLiteral("显示开始提示"));
    check(hasText(&game, QStringLiteral("最高分")), QStringLiteral("显示最高分摘要"));
    check(findButton(&game, QStringLiteral("开始游戏")) != nullptr, QStringLiteral("存在「开始游戏」入口"));
    check(findButton(&game, QStringLiteral("查看得分记录")) != nullptr, QStringLiteral("存在「查看得分记录」入口"));
    check(findButton(&game, QStringLiteral("游戏设置")) != nullptr, QStringLiteral("存在「游戏设置」入口"));
    check(findButton(&game, QStringLiteral("游戏帮助")) != nullptr, QStringLiteral("存在「游戏帮助」入口"));
    check(findButton(&game, QStringLiteral("退出游戏")) != nullptr, QStringLiteral("存在「退出游戏」入口"));
    snap(&game, QStringLiteral("01-待机界面.png"));

    section(QStringLiteral("1b. 画布外留白不触发跳跃（BUG-012）"));
    {
        game.resize(800, 720);        // 窗口比画布宽 → 左右出现留白
        pump(250);
        const QPointF scenePt = game.mapToScene(QPoint(10, 360));
        check(!game.scene()->sceneRect().contains(scenePt),
              QStringLiteral("该点确实落在画布外留白处"));
        clickWidget(game.viewport(), QPoint(10, 360));
        pump(200);
        check(hasText(&game, QStringLiteral("桌面 FlyBird")),
              QStringLiteral("点击留白不触发开局（仍在主菜单）"));
        game.resize(480, 720);
        pump(250);
    }

    section(QStringLiteral("1c. 关于我们（开发团队）"));
    check(findButton(&game, QStringLiteral("关于我们")) != nullptr,
          QStringLiteral("存在「关于我们」入口"));
    check(clickButton(&game, QStringLiteral("关于我们")), QStringLiteral("点击「关于我们」"));
    check(hasText(&game, QStringLiteral("6 人桌面版 FlyBird")), QStringLiteral("显示团队信息"));
    check(hasText(&game, QStringLiteral("陈昊哲")) && hasText(&game, QStringLiteral("仲雯"))
              && hasText(&game, QStringLiteral("刘一霖 · 田浩铭"))
              && hasText(&game, QStringLiteral("周忠泽"))
              && hasText(&game, QStringLiteral("李泽轩")),
          QStringLiteral("6 名成员全部列出"));
    check(hasText(&game, QStringLiteral("项目经理（兼需求）"))
              && hasText(&game, QStringLiteral("测试工程师")),
          QStringLiteral("显示角色与核心职责"));
    check(findButton(&game, QStringLiteral("开始游戏")) == nullptr,
          QStringLiteral("面板打开时主菜单按钮收起"));
    check(clickButton(&game, QStringLiteral("返回")), QStringLiteral("点击「返回」关闭关于我们"));
    check(findButton(&game, QStringLiteral("开始游戏")) != nullptr,
          QStringLiteral("关闭后主菜单恢复"));

    section(QStringLiteral("2. 设置界面（SRS 4.4.4 / UC-008）"));
    check(clickButton(&game, QStringLiteral("游戏设置")), QStringLiteral("点击「游戏设置」"));
    check(hasText(&game, QStringLiteral("游戏设置")), QStringLiteral("设置面板打开"));
    check(findButton(&game, QStringLiteral("简单")) && findButton(&game, QStringLiteral("普通"))
              && findButton(&game, QStringLiteral("困难")),
          QStringLiteral("难度三个单选项"));
    check(findButton(&game, QStringLiteral("恢复默认")) && findButton(&game, QStringLiteral("保存"))
              && findButton(&game, QStringLiteral("返回")),
          QStringLiteral("恢复默认 / 保存 / 返回"));

    check(clickButton(&game, QStringLiteral("困难")), QStringLiteral("选择「困难」"));
    UiButton* hardButton = findButton(&game, QStringLiteral("困难"));
    check(hardButton && hardButton->isChecked(), QStringLiteral("困难按钮为选中态"));

    UiSlider* slider = findSlider(&game);
    check(slider != nullptr, QStringLiteral("存在音量滑动条"));
    if (slider) {
        const QRectF rect = slider->sceneBoundingRect();
        // 与 UiSlider 内部几何保持一致：左留白 10、右侧文字区 46 + 间隔 8
        const qreal trackLeft  = 10.0;
        const qreal trackWidth = rect.width() - 10.0 - 46.0 - 8.0;
        const QPoint point = game.mapFromScene(
            QPointF(rect.left() + trackLeft + trackWidth * 0.30, rect.center().y()));
        clickWidget(game.viewport(), point);
        pump(60);
        check(slider->value() >= 25 && slider->value() <= 35,
              QStringLiteral("拖动音量到 30%% 附近（实际 %1%%）").arg(slider->value()));
        check(rect.right() <= 370.0, QStringLiteral("滑动条未超出设置卡片右边界"));
    }
    snap(&game, QStringLiteral("02-设置界面.png"));

    check(clickButton(&game, QStringLiteral("保存")), QStringLiteral("点击「保存」"));
    pump(120);
    check(!hasText(&game, QStringLiteral("游戏设置")), QStringLiteral("保存后面板关闭"));

    {
        SaveManager manager;
        bool ok = false;
        QString error;
        const SaveData data = manager.load(&ok, &error);
        check(ok && data.settings.difficulty == QStringLiteral("hard"),
              QStringLiteral("存档：难度已写为 hard"), data.settings.difficulty);
        check(data.settings.volume >= 25 && data.settings.volume <= 35,
              QStringLiteral("存档：音量已写入（%1）").arg(data.settings.volume));
    }

    section(QStringLiteral("3. 得分记录（SRS 4.4.4 / UC-007）"));
    press(&game, Qt::Key_L);
    pump(150);
    check(hasText(&game, QStringLiteral("得分记录")), QStringLiteral("记录面板打开"));
    check(hasText(&game, QStringLiteral("历史最高")), QStringLiteral("显示历史最高分"));
    check(hasText(&game, QStringLiteral("简单")) && hasText(&game, QStringLiteral("普通"))
              && hasText(&game, QStringLiteral("困难")),
          QStringLiteral("按难度分列最佳"));
    check(hasText(&game, QStringLiteral("7")), QStringLiteral("列表显示已有战绩"));
    snap(&game, QStringLiteral("03-得分记录.png"));

    section(QStringLiteral("4. 清空记录需二次确认"));
    check(clickButton(&game, QStringLiteral("清空记录")), QStringLiteral("第一次点击「清空记录」"));
    check(findButton(&game, QStringLiteral("确认清空")) != nullptr,
          QStringLiteral("进入二次确认态"));
    check(!hasText(&game, QStringLiteral("暂无记录")), QStringLiteral("此时尚未真的清空"));
    check(clickButton(&game, QStringLiteral("确认清空")), QStringLiteral("第二次点击「确认清空」"));
    pump(120);
    check(hasText(&game, QStringLiteral("暂无记录")), QStringLiteral("清空后显示暂无记录"));
    check(clickButton(&game, QStringLiteral("返回")), QStringLiteral("点击「返回」"));
    check(!hasText(&game, QStringLiteral("得分记录")), QStringLiteral("记录面板关闭"));

    section(QStringLiteral("5. 暂停界面（UC-006）"));
    press(&game, Qt::Key_Space);   // 待机 → 开局（进入待飞态）
    pump(120);
    press(&game, Qt::Key_Space);   // 待飞 → 正式起飞
    pump(200);
    // BUG-009：起飞瞬间暂停按钮就该出现，不必等下一次界面刷新
    UiButton* pauseBtn = findHudButton(&game, 362.0, 8.0);
    check(pauseBtn != nullptr && pauseBtn->isVisible(),
          QStringLiteral("起飞后右上角暂停按钮立即出现"));
    press(&game, Qt::Key_P);
    pump(150);
    check(hasText(&game, QStringLiteral("已暂停")), QStringLiteral("暂停面板出现"));
    check(findButton(&game, QStringLiteral("继续")) && findButton(&game, QStringLiteral("设置"))
              && findButton(&game, QStringLiteral("重新开始"))
              && findButton(&game, QStringLiteral("返回主菜单")),
          QStringLiteral("暂停面板四个按钮"));
    snap(&game, QStringLiteral("04-暂停界面.png"));

    // BUG-008：暂停态按 S 打开设置，Esc 关闭后必须回到暂停界面，而不是自己继续跑
    press(&game, Qt::Key_S);
    pump(150);
    check(hasText(&game, QStringLiteral("游戏设置")), QStringLiteral("暂停中按 S 打开设置"));
    press(&game, Qt::Key_Escape);
    pump(180);
    check(!hasText(&game, QStringLiteral("游戏设置")), QStringLiteral("设置面板已关闭"));
    check(hasText(&game, QStringLiteral("已暂停")),
          QStringLiteral("Esc 后回到暂停界面（未自动继续）"));

    check(clickButton(&game, QStringLiteral("继续")), QStringLiteral("点击「继续」"));
    pump(120);
    check(!hasText(&game, QStringLiteral("已暂停")), QStringLiteral("继续后暂停面板消失"));

    section(QStringLiteral("6. 防误触（SRS 4.1.2 / UC-003）"));
    {
        QGraphicsPixmapItem* bird = birdItem(&game);
        const qreal yBefore = bird ? bird->y() : -1.0;
        bool clicked = false;
        for (QGraphicsItem* item : game.scene()->items()) {
            if (auto* button = dynamic_cast<UiButton*>(item)) {
                if (button->isVisible() && button->text().isEmpty() && button->zValue() == 60) {
                    clickWidget(game.viewport(),
                                game.mapFromScene(button->sceneBoundingRect().center()));
                    clicked = true;
                    break;
                }
            }
        }
        pump(200);
        const qreal yAfter = bird ? bird->y() : -1.0;
        check(clicked, QStringLiteral("点击了 HUD 图标按钮"));
        check(yAfter > yBefore,
              QStringLiteral("小鸟仍在下降、未触发跳跃（%1 -> %2）").arg(yBefore).arg(yAfter));
        check(!hasText(&game, QStringLiteral("已暂停")), QStringLiteral("未误触发暂停"));
    }

    section(QStringLiteral("7. 窗口失焦自动暂停（SRS 5.2）"));
    {
        // 确保进入"已起飞的进行中"状态（上两节可能刚好坠地或停在待飞态）
        ensureRunning(&game);
        check(!hasText(&game, QStringLiteral("GAME OVER"))
                  && !hasText(&game, QStringLiteral("已暂停")),
              QStringLiteral("处于游戏进行中"));
        QFocusEvent focusOut(QEvent::FocusOut, Qt::ActiveWindowFocusReason);
        QApplication::sendEvent(&game, &focusOut);
        pump(150);
        check(hasText(&game, QStringLiteral("已暂停")), QStringLiteral("失焦后自动暂停"));
        snap(&game, QStringLiteral("05-失焦暂停.png"));
        press(&game, Qt::Key_P);
        pump(120);
    }

    section(QStringLiteral("7b. 局中改难度只影响下一局（BUG-006）"));
    {
        // 造一局"刚起飞"：先让上一局结束并等冷却，再重开 + 起飞，保证小鸟在高位有足够时间
        for (int i = 0; i < 200 && !hasText(&game, QStringLiteral("GAME OVER")); ++i) {
            pump(16);
        }
        ensureRunning(&game);          // 结算 → 重开（待飞态）
        pump(120);
        press(&game, Qt::Key_Space);   // 待飞 → 正式起飞
        pump(80);

        press(&game, Qt::Key_S);       // 局中打开设置（保存后回到游戏）
        pump(120);
        check(hasText(&game, QStringLiteral("游戏设置")), QStringLiteral("局中按 S 打开设置"));
        check(clickButton(&game, QStringLiteral("简单")), QStringLiteral("难度改为「简单」"));
        check(clickButton(&game, QStringLiteral("保存")), QStringLiteral("点击「保存」"));
        pump(80);
        // 本局开局难度是「困难」（第 2 节设定），局中改成简单后本局仍是困难
        check(hasText(&game, QStringLiteral("难度 困难")),
              QStringLiteral("本局 HUD 仍显示开局难度「困难」"));
        check(hasText(&game, QStringLiteral("下一局生效")),
              QStringLiteral("提示改为「下一局生效」"));
    }

    section(QStringLiteral("8. 结算界面按钮（SRS 4.4.3）"));
    {
        // 直接让小鸟坠地：不再操作即可
        for (int i = 0; i < 200 && !hasText(&game, QStringLiteral("GAME OVER")); ++i) {
            pump(16);
        }
        check(hasText(&game, QStringLiteral("GAME OVER")), QStringLiteral("进入结算界面"));

        // BUG-011：结算后 500ms 冷却是统一规则，点「重新开始」按钮同样要拦。
        // 注意：必须在结算刚弹出时立刻点，所以放在任何耗时的检查 / 截图之前。
        check(clickButton(&game, QStringLiteral("重新开始")), QStringLiteral("冷却期内点击「重新开始」"));
        check(hasText(&game, QStringLiteral("GAME OVER")),
              QStringLiteral("冷却期内未重开（仍停在结算界面）"));

        check(findButton(&game, QStringLiteral("重新开始"))
                  && findButton(&game, QStringLiteral("查看得分记录"))
                  && findButton(&game, QStringLiteral("返回主菜单"))
                  && findButton(&game, QStringLiteral("退出游戏")),
              QStringLiteral("结算界面四个操作按钮"));
        check(hasText(&game, QStringLiteral("本次得分"))
                  && hasText(&game, QStringLiteral("历史最高"))
                  && hasText(&game, QStringLiteral("难度")),
              QStringLiteral("结算信息：本次得分 / 历史最高 / 难度"));
        snap(&game, QStringLiteral("06-结算界面.png"));

        // BUG-010：结算界面上按 S 打开设置，Esc 关闭后必须回到结算界面
        press(&game, Qt::Key_S);
        pump(150);
        check(hasText(&game, QStringLiteral("游戏设置")), QStringLiteral("结算界面按 S 打开设置"));
        press(&game, Qt::Key_Escape);
        pump(200);
        check(hasText(&game, QStringLiteral("GAME OVER")),
              QStringLiteral("Esc 返回后仍是结算界面（结果与重开入口都在）"));
        check(hasText(&game, QStringLiteral("本次得分")), QStringLiteral("结算信息未被清空"));

        pump(600);   // 等冷却到期
        check(clickButton(&game, QStringLiteral("重新开始")), QStringLiteral("冷却到期后点击「重新开始」"));
        pump(150);
        check(!hasText(&game, QStringLiteral("GAME OVER")), QStringLiteral("重新开始后进入游戏"));
    }

    qInfo().noquote() << QStringLiteral("\n通过 %1 / %2").arg(g_pass).arg(g_pass + g_fail);
    if (g_fail > 0) {
        qWarning().noquote() << QStringLiteral("存在 %1 项失败").arg(g_fail);
        return 1;
    }
    qInfo().noquote() << QStringLiteral("全部通过");
    return 0;
}