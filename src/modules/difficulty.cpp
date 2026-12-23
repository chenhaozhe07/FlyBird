#include "difficulty.h"
#include "stageconstants.h"

#include <QRandomGenerator>

DifficultyConfig DifficultyConfig::forLevel(Difficulty level)
{
    DifficultyConfig cfg;
    cfg.level          = level;
    cfg.key            = keyOf(level);
    cfg.displayName    = displayNameOf(level);

    cfg.pipeWidth      = Stage::PipeWidth;
    cfg.pipeMinVisible = Stage::PipeMinVisible;
    cfg.spawnSpacing   = Stage::PipeSpacing;

    switch (level) {
    case Difficulty::Easy:
        cfg.gap           = 200;
        cfg.speedPxPerSec = 4 * 60.0;   // 4 px/帧 * 60 = 240 px/s
        break;
    case Difficulty::Hard:
        cfg.gap           = 150;
        cfg.speedPxPerSec = 6 * 60.0;   // 360 px/s
        break;
    case Difficulty::Normal:
    default:
        cfg.gap           = 180;
        cfg.speedPxPerSec = 5 * 60.0;   // 300 px/s
        break;
    }

    // 上管道高度区间：[80, 560 - gap - 80]
    //   简单 560-200-80 = 280；普通 = 300；困难 = 330
    cfg.topHeightMin = Stage::PipeMinVisible;
    cfg.topHeightMax = Stage::PlayableBottom - cfg.gap - Stage::PipeMinVisible;

    return cfg;
}

int DifficultyConfig::randomTopHeight() const
{
    if (topHeightMax <= topHeightMin) {
        return topHeightMin;   // 兜底，防止配置写错导致越界
    }
    // bounded(lowest, highest) 的 highest 是开区间，所以要 +1
    return QRandomGenerator::global()->bounded(topHeightMin, topHeightMax + 1);
}

QString DifficultyConfig::keyOf(Difficulty level)
{
    switch (level) {
    case Difficulty::Easy:   return QStringLiteral("easy");
    case Difficulty::Hard:   return QStringLiteral("hard");
    case Difficulty::Normal: break;
    }
    return QStringLiteral("normal");
}

QString DifficultyConfig::displayNameOf(Difficulty level)
{
    switch (level) {
    case Difficulty::Easy:   return QStringLiteral("简单");
    case Difficulty::Hard:   return QStringLiteral("困难");
    case Difficulty::Normal: break;
    }
    return QStringLiteral("普通");
}

Difficulty DifficultyConfig::fromKey(const QString& key, Difficulty fallback)
{
    const QString k = key.trimmed().toLower();
    if (k == QLatin1String("easy") || k == QStringLiteral("简单")) return Difficulty::Easy;
    if (k == QLatin1String("hard") || k == QStringLiteral("困难")) return Difficulty::Hard;
    if (k == QLatin1String("normal") || k == QStringLiteral("普通")) return Difficulty::Normal;
    return fallback;
}

QList<Difficulty> DifficultyConfig::allLevels()
{
    return QList<Difficulty>{ Difficulty::Easy, Difficulty::Normal, Difficulty::Hard };
}