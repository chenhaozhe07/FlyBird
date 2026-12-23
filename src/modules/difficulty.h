#ifndef FLYBIRD_DIFFICULTY_H
#define FLYBIRD_DIFFICULTY_H

#include <QList>
#include <QString>

enum class Difficulty {
    Easy   = 0,
    Normal = 1,   // 默认难度
    Hard   = 2
};

struct DifficultyConfig {
    Difficulty level       = Difficulty::Normal;
    QString    key;                                  // "easy" / "normal" / "hard"
    QString    displayName;                          // "简单" / "普通" / "困难"

    int   gap            = 180;   // 上下管道垂直间隙
    int   pipeWidth      = 52;    // 管道宽度
    int   pipeMinVisible = 80;    // 上下柱体最小可见高度
    qreal speedPxPerSec  = 300.0; // 左移速度，单位 px/秒（已按 60FPS 换算）

    int   spawnSpacing   = 220;   // 相邻两组管道水平间距
    int   topHeightMin   = 80;    // 上管道高度随机区间下界
    int   topHeightMax   = 300;   // 上管道高度随机区间上界（由 gap 推导）

    // 在 [topHeightMin, topHeightMax] 内均匀随机出一个上管道高度
    int randomTopHeight() const;

    // --- 工厂：难度 -> 配置 ---
    static DifficultyConfig forLevel(Difficulty level);

    // --- 字符串互转（存档 JSON 里存字符串，便于人眼阅读与版本兼容）---
    static QString    keyOf(Difficulty level);
    static QString    displayNameOf(Difficulty level);
    static Difficulty fromKey(const QString& key, Difficulty fallback = Difficulty::Normal);
    static QList<Difficulty> allLevels();
};

#endif // FLYBIRD_DIFFICULTY_H