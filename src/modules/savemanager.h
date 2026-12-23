#ifndef FLYBIRD_SAVEMANAGER_H
#define FLYBIRD_SAVEMANAGER_H

#include <QByteArray>
#include <QList>
#include <QMap>
#include <QString>

struct RoundRecord {
    int     score      = 0;
    QString difficulty;   // "easy" / "normal" / "hard"
    QString timestamp;    // ISO8601，如 "2026-11-30T10:20:30Z"
};

struct SaveSettings {
    QString difficulty = QStringLiteral("normal");
    bool    sfxEnabled = true;
    int     volume     = 70;                       // 0 ~ 100
    QString theme      = QStringLiteral("day");
    QString language   = QStringLiteral("zh_CN");
};

struct SaveData {
    QString version      = QStringLiteral("1.0");
    QString playerName   = QStringLiteral("Player");
    int     highScore    = 0;
    QMap<QString, int> highScoreByDiff;   // "easy" -> 12
    QList<RoundRecord> history;           // 最近 N 局，index 0 为最新
    SaveSettings settings;
};

class SaveManager
{
public:
    explicit SaveManager(const QString& filePath = QString());

    QString filePath() const { return m_filePath; }

    // 读取。ok 表示"数据可信"：文件不存在也算 true（首次运行，用默认值）；
    // 解析失败或校验失败为 false，此时返回默认数据。
    SaveData load(bool* ok = nullptr, QString* errorOut = nullptr) const;

    // 写入（原子）。失败时通过 errorOut 返回原因。
    bool save(const SaveData& data, QString* errorOut = nullptr) const;

    // 系统标准用户数据目录下的 save_data.json（SRS 6.1）
    static QString defaultFilePath();

    // 把一局战绩并入 SaveData（不落盘，只改内存对象）
    static void recordRound(SaveData& data, int score, const QString& difficultyKey,
                            int keepRecent = 10);

    // 对"规范化 JSON 字节串"计算加盐 SHA-256（public 便于单元测试）
    static QByteArray checksumOf(const QByteArray& canonicalJson);

private:
    QString m_filePath;
};

#endif // FLYBIRD_SAVEMANAGER_H