#include "scoremanager.h"

ScoreManager::ScoreManager(QObject* parent)
    : QObject(parent)
{
}

void ScoreManager::beginRound()
{
    m_score   = 0;
    m_newBest = false;
    emit scoreChanged(m_score);
}

int ScoreManager::addPassed(int count)
{
    if (count <= 0) {
        return m_score;
    }
    m_score += count;
    emit scoreChanged(m_score);
    return m_score;
}

void ScoreManager::setHighScore(int value)
{
    const int normalized = qMax(0, value);
    if (normalized == m_highScore) {
        return;
    }
    m_highScore = normalized;
    emit highScoreChanged(m_highScore);
}

void ScoreManager::setHighScoreFor(Difficulty level, int value)
{
    m_byDifficulty.insert(static_cast<int>(level), qMax(0, value));
}

int ScoreManager::highScoreFor(Difficulty level) const
{
    return m_byDifficulty.value(static_cast<int>(level), 0);
}

bool ScoreManager::submitRound(Difficulty level)
{
    // 破纪录判定：严格大于才算（平纪录不算 NEW BEST）
    m_newBest = (m_score > m_highScore);

    if (m_newBest) {
        m_highScore = m_score;
        emit highScoreChanged(m_highScore);
    }

    const int key = static_cast<int>(level);
    if (m_score > m_byDifficulty.value(key, 0)) {
        m_byDifficulty.insert(key, m_score);
    }

    return m_newBest;
}

void ScoreManager::resetAll()
{
    m_score     = 0;
    m_highScore = 0;
    m_newBest   = false;
    m_byDifficulty.clear();
    emit scoreChanged(m_score);
    emit highScoreChanged(m_highScore);
}

void ScoreManager::clearHistory()
{
    // 与 resetAll() 的区别：不动 m_score，本局继续玩、分数继续累计
    m_highScore = 0;
    m_newBest   = false;
    m_byDifficulty.clear();
    emit highScoreChanged(m_highScore);
}