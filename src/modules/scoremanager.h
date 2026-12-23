#ifndef FLYBIRD_SCOREMANAGER_H
#define FLYBIRD_SCOREMANAGER_H

#include "difficulty.h"

#include <QMap>
#include <QObject>

class ScoreManager : public QObject
{
    Q_OBJECT

public:
    explicit ScoreManager(QObject* parent = nullptr);

    // --- 本局 -----------------------------------------------------------------
    void beginRound();                      // 开新局：score = 0，清空破纪录标记
    int  addPassed(int count = 1);          // 穿过 n 组管道，返回新分数
    int  score() const { return m_score; }

    // --- 历史最高分 ------------------------------------------------------------
    void setHighScore(int value);                       // 启动时从存档灌入
    void setHighScoreFor(Difficulty level, int value);  // 分难度最高分
    int  highScore() const { return m_highScore; }
    int  highScoreFor(Difficulty level) const;

    // 结算：把本局分数并入最高分，返回"是否破纪录"（SRS 4.3.2 / 4.4.3 NEW! 角标）
    bool submitRound(Difficulty level);
    bool lastRoundWasNewBest() const { return m_newBest; }

    // 完整重置（仅用于"清空所有记录"这类操作）
    void resetAll();

    // 只清历史数据（最高分 + 分难度最佳 + 破纪录标记），保留本局进行中的分数。
    // BUG-007：玩家在局中打开"清空记录"，不应把正在玩的这一局分数一起清零。
    void clearHistory();

signals:
    void scoreChanged(int score);
    void highScoreChanged(int highScore);

private:
    int  m_score    = 0;
    int  m_highScore = 0;
    bool m_newBest  = false;
    QMap<int, int> m_byDifficulty;   // key = static_cast<int>(Difficulty)
};

#endif // FLYBIRD_SCOREMANAGER_H