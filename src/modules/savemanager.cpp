#include "savemanager.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QSaveFile>
#include <QStandardPaths>
#include <QDateTime>

namespace {

const char* const kChecksumSalt = "flybird-salt-2026-v1";

// D-10：存档被判定为损坏/被篡改时，先把原文件另存一份 .bad，
// 避免下一次成功写入把它彻底覆盖，出问题时还能人工找回来。
void backupCorruptFile(const QString& path)
{
    if (path.isEmpty()) {
        return;
    }
    const QString backup = path + QStringLiteral(".bad");
    QFile::remove(backup);            // 只保留最近一次损坏现场
    QFile::copy(path, backup);
}

QJsonObject toJson(const SaveData& data)
{
    QJsonObject root;
    root.insert(QStringLiteral("version"),     data.version);
    root.insert(QStringLiteral("player_name"), data.playerName);
    root.insert(QStringLiteral("high_score"),  data.highScore);

    QJsonObject byDiff;
    for (auto it = data.highScoreByDiff.constBegin();
         it != data.highScoreByDiff.constEnd(); ++it) {
        byDiff.insert(it.key(), it.value());
    }
    root.insert(QStringLiteral("high_score_by_diff"), byDiff);

    QJsonArray history;
    for (const RoundRecord& record : data.history) {
        QJsonObject item;
        item.insert(QStringLiteral("score"),      record.score);
        item.insert(QStringLiteral("difficulty"), record.difficulty);
        item.insert(QStringLiteral("timestamp"),  record.timestamp);
        history.append(item);
    }
    root.insert(QStringLiteral("history"), history);

    QJsonObject settings;
    settings.insert(QStringLiteral("difficulty"),  data.settings.difficulty);
    settings.insert(QStringLiteral("sfx_enabled"), data.settings.sfxEnabled);
    settings.insert(QStringLiteral("volume"),      data.settings.volume);
    settings.insert(QStringLiteral("theme"),       data.settings.theme);
    settings.insert(QStringLiteral("language"),    data.settings.language);
    root.insert(QStringLiteral("settings"), settings);

    return root;
}

} // namespace

SaveManager::SaveManager(const QString& filePath)
    : m_filePath(filePath.isEmpty() ? defaultFilePath() : filePath)
{
}

QString SaveManager::defaultFilePath()
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    return QDir(dir).filePath(QStringLiteral("save_data.json"));
}

QByteArray SaveManager::checksumOf(const QByteArray& canonicalJson)
{
    return QCryptographicHash::hash(
               canonicalJson + QByteArray(kChecksumSalt),
               QCryptographicHash::Sha256).toHex();
}

SaveData SaveManager::load(bool* ok, QString* errorOut) const
{
    auto finish = [ok, errorOut](bool good, const QString& message) {
        if (ok) {
            *ok = good;
        }
        if (errorOut) {
            *errorOut = message;
        }
    };

    SaveData data;   // 默认值即为"首次运行"的合法状态

    QFile file(m_filePath);
    if (!file.exists()) {
        finish(true, QStringLiteral("存档不存在，使用默认数据（首次运行）"));
        return data;
    }
    if (!file.open(QIODevice::ReadOnly)) {
        finish(false, QStringLiteral("无法打开存档：%1").arg(file.errorString()));
        return data;
    }

    const QByteArray raw = file.readAll();
    file.close();

    QJsonParseError parseError{};
    const QJsonDocument document = QJsonDocument::fromJson(raw, &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        backupCorruptFile(m_filePath);
        finish(false, QStringLiteral("存档 JSON 解析失败：%1").arg(parseError.errorString()));
        return data;
    }

    QJsonObject root = document.object();

    // --- 完整性校验：校验对象必须与写入时**完全一致**（去掉 checksum 字段） ---
    const QString storedChecksum = root.value(QStringLiteral("checksum")).toString();
    root.remove(QStringLiteral("checksum"));

    if (!storedChecksum.isEmpty()) {
        const QByteArray canonical = QJsonDocument(root).toJson(QJsonDocument::Compact);
        const QByteArray actual    = checksumOf(canonical);
        if (actual != storedChecksum.toLatin1()) {
            backupCorruptFile(m_filePath);
            finish(false, QStringLiteral("存档校验失败（可能被外部修改），已回退到默认数据"));
            return data;
        }
    }

    // --- 逐字段读取，缺失字段一律回退默认值（向前兼容） ----------------------
    data.version    = root.value(QStringLiteral("version")).toString(data.version);
    data.playerName = root.value(QStringLiteral("player_name")).toString(data.playerName);
    data.highScore  = qMax(0, root.value(QStringLiteral("high_score")).toInt(0));

    const QJsonObject byDiff = root.value(QStringLiteral("high_score_by_diff")).toObject();
    for (auto it = byDiff.constBegin(); it != byDiff.constEnd(); ++it) {
        data.highScoreByDiff.insert(it.key(), qMax(0, it.value().toInt(0)));
    }

    const QJsonArray history = root.value(QStringLiteral("history")).toArray();
    for (const QJsonValue value : history) {
        const QJsonObject item = value.toObject();
        RoundRecord record;
        record.score      = qMax(0, item.value(QStringLiteral("score")).toInt(0));
        record.difficulty = item.value(QStringLiteral("difficulty")).toString(QStringLiteral("normal"));
        record.timestamp  = item.value(QStringLiteral("timestamp")).toString();
        data.history.append(record);
    }

    const QJsonObject settings = root.value(QStringLiteral("settings")).toObject();
    data.settings.difficulty  = settings.value(QStringLiteral("difficulty")).toString(data.settings.difficulty);
    data.settings.sfxEnabled  = settings.value(QStringLiteral("sfx_enabled")).toBool(data.settings.sfxEnabled);
    data.settings.volume      = qBound(0, settings.value(QStringLiteral("volume")).toInt(data.settings.volume), 100);
    data.settings.theme       = settings.value(QStringLiteral("theme")).toString(data.settings.theme);
    data.settings.language    = settings.value(QStringLiteral("language")).toString(data.settings.language);

    finish(true, QString());
    return data;
}

bool SaveManager::save(const SaveData& data, QString* errorOut) const
{
    auto fail = [errorOut](const QString& message) {
        if (errorOut) {
            *errorOut = message;
        }
        return false;
    };

    QJsonObject root = toJson(data);

    // 校验和基于"不含 checksum 的规范化 JSON"，与 load() 的算法严格对称。
    // QJsonObject 内部按 key 排序，所以 Compact 序列化是确定性的。
    const QByteArray canonical = QJsonDocument(root).toJson(QJsonDocument::Compact);
    root.insert(QStringLiteral("checksum"), QString::fromLatin1(checksumOf(canonical)));

    const QByteArray payload = QJsonDocument(root).toJson(QJsonDocument::Indented);

    // --- 确保目录存在 ---------------------------------------------------------
    const QFileInfo info(m_filePath);
    const QString directory = info.absolutePath();
    if (!QDir().mkpath(directory)) {
        return fail(QStringLiteral("无法创建目录：%1").arg(directory));
    }

    // --- 原子写入：QSaveFile 在 commit() 时才 rename 到目标路径 -----------------
    QSaveFile file(m_filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        return fail(QStringLiteral("无法写入存档：%1").arg(file.errorString()));
    }
    if (file.write(payload) != payload.size()) {
        file.cancelWriting();
        return fail(QStringLiteral("写入不完整：%1").arg(file.errorString()));
    }
    if (!file.commit()) {
        return fail(QStringLiteral("提交存档失败：%1").arg(file.errorString()));
    }
    return true;
}

void SaveManager::recordRound(SaveData& data, int score, const QString& difficultyKey,
                              int keepRecent)
{
    RoundRecord record;
    record.score      = score;
    record.difficulty = difficultyKey;
    record.timestamp  = QDateTime::currentDateTimeUtc().toString(Qt::ISODate);

    data.history.prepend(record);

    // 只保留最近 keepRecent 局（SRS 4.4.4：最近 5~10 局）
    while (data.history.size() > keepRecent) {
        data.history.removeLast();
    }

    data.highScore = qMax(data.highScore, score);
    if (score > data.highScoreByDiff.value(difficultyKey, 0)) {
        data.highScoreByDiff.insert(difficultyKey, score);
    }
}