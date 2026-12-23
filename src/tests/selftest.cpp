// ============================================================================
// selftest.cpp —— 田浩铭四模块的无界面自测（供李泽轩做回归基线）
//
// 覆盖：难度配置 / 管道几何 / 碰撞判定 / 管道管理器计分与回收 / 计分与破纪录 /
//       存档往返·篡改·缺文件 / 音效降级
//
// 用法：qmake && make && ./selftest     返回码 0 = 全通过
// ============================================================================

#include "audiomanager.h"
#include "collisionresolver.h"
#include "difficulty.h"
#include "obstacle.h"
#include "pipepair.h"
#include "pipemanager.h"
#include "savemanager.h"
#include "scoremanager.h"
#include "stageconstants.h"

#include <QApplication>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QLibraryInfo>
#include <QGraphicsRectItem>
#include <QGraphicsScene>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>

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

static int g_total  = 0;
static int g_failed = 0;

static void check(bool condition, const QString& name, const QString& detail = QString())
{
    ++g_total;
    if (condition) {
        qInfo().noquote() << "  PASS   " << name;
    } else {
        ++g_failed;
        qWarning().noquote() << "  FAIL   " << name
                             << (detail.isEmpty() ? QString() : QStringLiteral("   <- ") + detail);
    }
}

static void section(const QString& title)
{
    qInfo().noquote() << "\n===" << title << "===";
}

// ---------------------------------------------------------------------------
// 1. 难度配置（SRS 4.2.3）
// ---------------------------------------------------------------------------
static void testDifficulty()
{
    section(QStringLiteral("难度配置"));

    const DifficultyConfig easy   = DifficultyConfig::forLevel(Difficulty::Easy);
    const DifficultyConfig normal = DifficultyConfig::forLevel(Difficulty::Normal);
    const DifficultyConfig hard   = DifficultyConfig::forLevel(Difficulty::Hard);

    check(easy.gap == 200 && qFuzzyCompare(easy.speedPxPerSec, 240.0),
          QStringLiteral("简单：gap 200 / 240 px·s⁻¹"));
    check(normal.gap == 180 && qFuzzyCompare(normal.speedPxPerSec, 300.0),
          QStringLiteral("普通：gap 180 / 300 px·s⁻¹"));
    check(hard.gap == 150 && qFuzzyCompare(hard.speedPxPerSec, 360.0),
          QStringLiteral("困难：gap 150 / 360 px·s⁻¹"));

    check(normal.topHeightMax == 300, QStringLiteral("普通 topHeightMax = 560-180-80 = 300"));
    check(hard.topHeightMax == 330,   QStringLiteral("困难 topHeightMax = 330"));
    check(easy.topHeightMax == 280,   QStringLiteral("简单 topHeightMax = 280"));

    // 随机高度必须落在区间内（跑 2000 次，抓越界）
    for (Difficulty level : DifficultyConfig::allLevels()) {
        const DifficultyConfig cfg = DifficultyConfig::forLevel(level);
        bool inRange = true;
        for (int i = 0; i < 2000; ++i) {
            const int h = cfg.randomTopHeight();
            if (h < cfg.topHeightMin || h > cfg.topHeightMax) {
                inRange = false;
                break;
            }
        }
        check(inRange, QStringLiteral("%1：随机上管高度均在 [%2, %3] 内")
                           .arg(cfg.displayName).arg(cfg.topHeightMin).arg(cfg.topHeightMax));
    }

    check(DifficultyConfig::fromKey(QStringLiteral("hard")) == Difficulty::Hard,
          QStringLiteral("字符串 → 难度 互转"));
    check(DifficultyConfig::fromKey(QStringLiteral("不存在的")) == Difficulty::Normal,
          QStringLiteral("非法难度回退为普通"));
}

// ---------------------------------------------------------------------------
// 2. 管道几何（SRS 4.2.3）：外接矩形含间隙，形状不含
// ---------------------------------------------------------------------------
static void testPipeGeometry()
{
    section(QStringLiteral("管道几何"));

    const DifficultyConfig cfg = DifficultyConfig::forLevel(Difficulty::Normal);
    PipePair pipe(cfg);

    check(pipe.gap() == 180, QStringLiteral("间隙取配置值"));
    check(pipe.gapBottomY() - pipe.gapTopY() == 180, QStringLiteral("gapTop/gapBottom 自洽"));
    check(qFuzzyCompare(pipe.boundingRect().height(), qreal(Stage::SceneHeight)),
          QStringLiteral("外接矩形覆盖整列（含间隙）"),
          QStringLiteral("实际 %1").arg(pipe.boundingRect().height()));

    // 间隙正中：不在碰撞形状里
    const QPointF gapCenter(Stage::PipeWidth / 2.0, pipe.gapTopY() + pipe.gap() / 2.0);
    check(!pipe.shape().contains(gapCenter), QStringLiteral("间隙正中不在 shape 内（关键）"));

    // 上柱体内部：在碰撞形状里
    const QPointF inTop(Stage::PipeWidth / 2.0, pipe.gapTopY() / 2.0);
    check(pipe.shape().contains(inTop), QStringLiteral("上柱体内部在 shape 内"));

    // 下柱体内部
    const QPointF inBottom(Stage::PipeWidth / 2.0, pipe.gapBottomY() + 5);
    check(pipe.shape().contains(inBottom), QStringLiteral("下柱体内部在 shape 内"));

    check(pipe.solidRects().size() == 2, QStringLiteral("实体矩形恰好 2 块"));
    check(qFuzzyCompare(pipe.x(), qreal(Stage::PipeSpawnX)), QStringLiteral("生成于 x = 400"));
}

// ---------------------------------------------------------------------------
// 3. 碰撞（SRS 4.3.1）
// ---------------------------------------------------------------------------
static void testCollision()
{
    section(QStringLiteral("碰撞判定"));

    QGraphicsScene scene;
    const DifficultyConfig cfg = DifficultyConfig::forLevel(Difficulty::Normal);

    auto* pipe = new PipePair(cfg);      // 交给场景托管，避免栈对象被二次释放
    scene.addItem(pipe);

    auto* bird = new QGraphicsRectItem(0, 0, Stage::BirdWidth, Stage::BirdHeight);
    scene.addItem(bird);

    const QList<Obstacle*> obstacles{ pipe };
    const qreal overlapX = pipe->x() + 10;   // 与管道水平重叠

    // 3.1 间隙正中 → 不碰撞
    bird->setPos(overlapX, pipe->gapTopY() + (pipe->gap() - Stage::BirdHeight) / 2.0);
    auto result = CollisionResolver::check(bird, obstacles, Stage::PlayableBottom);
    check(result.type == CollisionResolver::HitType::None,
          QStringLiteral("从间隙正中穿过不判碰撞"));

    // 3.2 撞上管道
    bird->setPos(overlapX, pipe->gapTopY() - Stage::BirdHeight / 2.0);
    result = CollisionResolver::check(bird, obstacles, Stage::PlayableBottom);
    check(result.type == CollisionResolver::HitType::Pipe, QStringLiteral("撞击上管道 → Pipe"));

    // 3.3 撞下管道
    bird->setPos(overlapX, pipe->gapBottomY() - Stage::BirdHeight / 2.0);
    result = CollisionResolver::check(bird, obstacles, Stage::PlayableBottom);
    check(result.type == CollisionResolver::HitType::Pipe, QStringLiteral("撞击下管道 → Pipe"));

    // 3.4 触地致死（SRS 4.3.1 + 交接清单 B-02）
    bird->setPos(Stage::BirdX, Stage::PlayableBottom - Stage::BirdHeight + 1);
    result = CollisionResolver::check(bird, obstacles, Stage::PlayableBottom);
    check(result.type == CollisionResolver::HitType::Ground, QStringLiteral("触地 → Ground"));

    // 3.5 空中下落但未触地 → 不判
    bird->setPos(Stage::BirdX, Stage::PlayableBottom - Stage::BirdHeight - 60);
    result = CollisionResolver::check(bird, obstacles, Stage::PlayableBottom);
    check(result.type == CollisionResolver::HitType::None, QStringLiteral("未触地不判 Ground"));
}

// ---------------------------------------------------------------------------
// 4. 管道管理器：生成 / 计分一次 / 回收（SRS 4.2.3 + 4.3.2）
// ---------------------------------------------------------------------------
static void testPipeManager()
{
    section(QStringLiteral("管道管理器"));

    QGraphicsScene scene;
    const DifficultyConfig cfg = DifficultyConfig::forLevel(Difficulty::Normal);

    PipeManager manager;
    manager.reset(&scene, cfg);
    check(manager.obstacles().size() == 1, QStringLiteral("开局立即生成第一组"));

    const qreal dt = 1.0 / 60.0;
    int totalPassed = 0;
    int maxOnScreen = 0;

    for (int frame = 0; frame < 60 * 20; ++frame) {   // 模拟 20 秒
        totalPassed += manager.advance(dt, Stage::BirdX);
        maxOnScreen = qMax(maxOnScreen, manager.obstacles().size());
    }

    // 理论值：第一组 1.17 s 后计分，其后每 220/300 = 0.733 s 一组 → 约 26 次
    check(totalPassed >= 22 && totalPassed <= 30,
          QStringLiteral("20 秒计分次数在合理区间（实际 %1）").arg(totalPassed));
    check(maxOnScreen <= 3, QStringLiteral("同屏最多 3 组管道（实际 %1）").arg(maxOnScreen));
    check(manager.obstacles().size() <= 3, QStringLiteral("管道被及时回收，无堆积"));

    // 同一组管道不得重复计分：
    //   第一组在 1.17 s 通过；1.3 s 时只应有 1 次计分（若重复计分会 >=2）
    manager.reset(&scene, cfg);
    int passes = 0;
    for (int frame = 0; frame < 78; ++frame) {          // 1.3 s
        passes += manager.advance(dt, Stage::BirdX);
    }
    check(passes == 1, QStringLiteral("1.3 秒内恰好计分 1 次（实际 %1）").arg(passes));

    // 累计到 2.9 s：3 组通过 → 恰好 3 分，证明每组只计一次
    for (int frame = 0; frame < 96; ++frame) {          // 再加 1.6 s
        passes += manager.advance(dt, Stage::BirdX);
    }
    check(passes == 3, QStringLiteral("2.9 秒内恰好计分 3 次（实际 %1）").arg(passes));

    // 换难度：速度更快，同样时间走得更远
    manager.reset(&scene, DifficultyConfig::forLevel(Difficulty::Hard));
    for (int frame = 0; frame < 60; ++frame) {
        manager.advance(dt, Stage::BirdX);
    }
    const qreal hardX = manager.obstacles().isEmpty() ? 0.0 : manager.obstacles().first()->x();
    check(hardX < Stage::PipeSpawnX - 350,
          QStringLiteral("困难模式 1 秒位移约 360 px（实际 x=%1）").arg(hardX));
}

// ---------------------------------------------------------------------------
// 5. 计分与破纪录（SRS 4.3.2）
// ---------------------------------------------------------------------------
static void testScoreManager()
{
    section(QStringLiteral("计分与破纪录"));

    ScoreManager score;
    score.setHighScore(10);

    score.beginRound();
    score.addPassed(3);
    check(score.score() == 3, QStringLiteral("本局得分为 3"));
    check(!score.submitRound(Difficulty::Normal), QStringLiteral("3 < 10 → 不破纪录"));
    check(score.highScore() == 10, QStringLiteral("最高分仍为 10"));

    score.beginRound();
    score.addPassed(11);
    check(score.submitRound(Difficulty::Normal), QStringLiteral("11 > 10 → 破纪录"));
    check(score.highScore() == 11, QStringLiteral("最高分更新为 11"));
    check(score.highScoreFor(Difficulty::Normal) == 11, QStringLiteral("分难度最高分同步"));
    check(score.highScoreFor(Difficulty::Hard) == 0, QStringLiteral("未玩过的难度为 0"));

    score.beginRound();
    score.addPassed(11);
    check(!score.submitRound(Difficulty::Normal), QStringLiteral("平纪录不算 NEW BEST"));

    // 重开只清本局分，不动历史最高分（易错点）
    score.beginRound();
    check(score.score() == 0 && score.highScore() == 11,
          QStringLiteral("重开清本局分但保留最高分"));

    // BUG-007："清空记录"只清历史与最高分，本局进行中的分数必须保留
    score.beginRound();
    score.addPassed(4);
    score.setHighScore(20);
    score.clearHistory();
    check(score.score() == 4, QStringLiteral("清空历史后本局分仍为 4（BUG-007）"));
    check(score.highScore() == 0 && score.highScoreFor(Difficulty::Normal) == 0,
          QStringLiteral("清空历史后最高分与分难度最佳归零"));
}

// ---------------------------------------------------------------------------
// 6. 存档：往返 / 篡改 / 缺文件（SRS 5.3 + 6.1 + 6.2）
// ---------------------------------------------------------------------------
static void testSaveManager()
{
    section(QStringLiteral("存档"));

    QTemporaryDir tmp;
    if (!tmp.isValid()) {
        check(false, QStringLiteral("创建临时目录失败"));
        return;
    }
    const QString path = tmp.filePath(QStringLiteral("save_data.json"));
    const SaveManager saver(path);

    bool ok = false;
    QString error;

    // 6.1 文件不存在 = 首次运行，用默认值且不算错误
    SaveData data = saver.load(&ok, &error);
    check(ok && data.highScore == 0, QStringLiteral("缺文件时返回默认数据且 ok=true"));

    // 6.2 往返一致
    data.highScore = 42;
    data.highScoreByDiff.insert(QStringLiteral("hard"), 42);
    data.settings.difficulty = QStringLiteral("hard");
    data.settings.volume     = 55;
    data.settings.sfxEnabled = false;
    SaveManager::recordRound(data, 42, QStringLiteral("hard"));
    check(saver.save(data, &error), QStringLiteral("保存成功"), error);

    const SaveData loaded = saver.load(&ok, &error);
    check(ok, QStringLiteral("读取校验通过"));
    check(loaded.highScore == 42, QStringLiteral("high_score 往返一致"));
    check(loaded.settings.difficulty == QStringLiteral("hard"), QStringLiteral("难度设置往返一致"));
    check(loaded.settings.volume == 55, QStringLiteral("音量往返一致"));
    check(loaded.settings.sfxEnabled == false, QStringLiteral("静音开关往返一致"));
    check(loaded.history.size() == 1 && loaded.history.first().score == 42,
          QStringLiteral("历史记录往返一致"));

    // 6.3 篡改：改分数但不改 checksum → 必须被拒绝
    {
        QFile file(path);
        if (file.open(QIODevice::ReadOnly)) {
            const QByteArray raw = file.readAll();
            file.close();

            QJsonObject object = QJsonDocument::fromJson(raw).object();
            object.insert(QStringLiteral("high_score"), 99999);

            if (file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
                file.write(QJsonDocument(object).toJson(QJsonDocument::Indented));
                file.close();
            }
        }
    }

    const SaveData tampered = saver.load(&ok, &error);
    check(!ok, QStringLiteral("篡改后校验失败（ok=false）"));
    check(tampered.highScore == 0, QStringLiteral("篡改后回退默认值，不采用 99999"));

    // 6.4 损坏的 JSON 不得崩溃
    {
        QFile file(path);
        if (file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
            file.write("{ this is not json ");
            file.close();
        }
    }
    const SaveData broken = saver.load(&ok, &error);
    check(!ok && broken.highScore == 0, QStringLiteral("损坏 JSON 安全回退"));

    // 6.5 历史上限
    SaveData many;
    for (int i = 0; i < 25; ++i) {
        SaveManager::recordRound(many, i, QStringLiteral("normal"), 10);
    }
    check(many.history.size() == 10, QStringLiteral("历史记录只保留最近 10 局"));
    check(many.history.first().score == 24, QStringLiteral("最新一局排在最前"));
}

// ---------------------------------------------------------------------------
// 7. 音效降级（SRS 5.2）
// ---------------------------------------------------------------------------
static void testAudio()
{
    section(QStringLiteral("音效"));

    AudioManager audio;

    audio.setVolume(150);
    check(audio.volume() == 100, QStringLiteral("音量上限钳位 100"));
    audio.setVolume(-5);
    check(audio.volume() == 0, QStringLiteral("音量下限钳位 0"));

    audio.setVolume(70);
    audio.play(AudioManager::Sfx::Flap);   // 即使资源缺失也不得崩溃
    check(true, QStringLiteral("播放（含资源缺失）不崩溃"));

    audio.setEnabled(false);
    check(!audio.isEnabled(), QStringLiteral("静音开关生效"));
    audio.play(AudioManager::Sfx::Hit);
    check(true, QStringLiteral("静音状态下播放不崩溃"));
}

int main(int argc, char* argv[])
{
    enableOffscreenIfAvailable();

    QApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("HUST-CS"));
    QCoreApplication::setApplicationName(QStringLiteral("FlyBirdSelfTest"));

    qInfo().noquote() << "FlyBird 自测开始（田浩铭四模块）";

    testDifficulty();
    testPipeGeometry();
    testCollision();
    testPipeManager();
    testScoreManager();
    testSaveManager();
    testAudio();

    qInfo().noquote() << QStringLiteral("\n通过 %1 / %2").arg(g_total - g_failed).arg(g_total);
    if (g_failed > 0) {
        qWarning().noquote() << QStringLiteral("存在 %1 项失败").arg(g_failed);
        return 1;
    }
    qInfo().noquote() << "全部通过";
    return 0;
}