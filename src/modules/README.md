# modules/ —— 管道 · 碰撞 · 计分 · 难度 · 音效 · 存档

> 责任人：田浩铭
> 对应需求：SRS 4.2.3（管道）、4.3.1（碰撞）、4.3.2（计分/最高分）、
> 4.2.4/4.4.4（难度）、7.2（音频接口）、5.3 + 6.1 + 6.2（持久化与校验）

本目录是**可独立编译**的一组类，不依赖 `Game` 类。目的是让"管道/计分/存档"
能被单独实现、单独测试，再以最小改动接进主循环。

---

## 一、文件一览

| 文件 | 类 / 内容 | 一句话职责 | 对应条款 |
| :--- | :--- | :--- | :--- |
| `stageconstants.h` | `namespace Stage` | 所有逻辑坐标常量（400/600/560/100/52…），消灭魔法数字 | 4.2.1 |
| `difficulty.h/.cpp` | `Difficulty`、`DifficultyConfig` | 难度 = 一份纯数据；工厂方法 `forLevel()` | 4.2.3、4.4.4 |
| `obstacle.h/.cpp` | `Obstacle` | 障碍物**抽象基类**：`advanceMotion()` / `solidRects()` 纯虚 | 4.2.3、交接清单三 |
| `pipepair.h/.cpp` | `PipePair : Obstacle` | 上下成对管道：翻转上管、随机高度、`shape()` 挖掉间隙 | 4.2.3 |
| `pipemanager.h/.cpp` | `PipeManager` | 生成/移动/计分判定/回收；`advance()` 返回本帧新增通过数 | 4.2.3、4.3.2 |
| `collisionresolver.h/.cpp` | `CollisionResolver` | 两级碰撞（AABB → shape）+ 地面致死 + 2.5px 内缩 | 4.3.1 |
| `scoremanager.h/.cpp` | `ScoreManager` | 本局分数、历史最高分、破纪录判定；信号通知 UI | 4.3.2 |
| `savemanager.h/.cpp` | `SaveManager`、`SaveData` | JSON 读写 + SHA-256 加盐校验 + `QSaveFile` 原子写 | 5.3、6.1、6.2 |
| `audiomanager.h/.cpp` | `AudioManager` | `QSoundEffect` 短音效池，资源缺失静默降级 | 4.1.2、4.3.1、4.3.2、7.2 |
| `modules.pri` | qmake 片段 | 一行 `include()` 接入工程 | — |

---

## 二、接入工程（**已完成**，以下为说明）

> 当前仓库里 `flyBrid.pro` 已经 `include(modules/modules.pri)`，`qrc.qrc` 已登记音效，
> `main.cpp` 已设置 org/app 名。若从零复刻，按下面 3 步做。

### 第 1 步：让 qmake 认识这些文件

在 `flyBrid.pro` **末尾**追加一行：

```qmake
include(modules/modules.pri)
```

然后在 Qt Creator 里执行 **构建 → 执行 qmake**，项目树中即可看到全部文件。

> `modules.pri` 里有一行 `QT += multimedia`。若你的 Qt 未安装 Multimedia 模块，
> qmake 会报 `Unknown module(s) in QT: multimedia`，把那一行注释掉即可
> （`audiomanager.cpp` 已用 `__has_include` 做了降级，静音但不报错）。

### 第 2 步：登记音效资源（与周忠泽对接）

把 3 个 wav 放进 `assets/sounds/`，并在 `qrc.qrc` 里**另起一个 prefix + alias**：

```xml
<qresource prefix="/sounds">
    <file alias="wing.wav">assets/sounds/wing.wav</file>
    <file alias="point.wav">assets/sounds/point.wav</file>
    <file alias="hit.wav">assets/sounds/hit.wav</file>
</qresource>
```

代码里的常量是 `":/sounds/wing.wav"`（冒号路径，给 `QFile::exists` 用），
传给 `QSoundEffect::setSource` 时拼成 `qrc:/sounds/wing.wav`。
**注意**：Qt 6 中 `QFile::exists("qrc:/...")` 返回 false，写成 `qrc:/` 会导致永远找不到资源。

### 第 3 步：在 `main.cpp` 里设置组织名与应用名

```cpp
int main(int argc, char* argv[]) {
    QApplication a(argc, argv);
    QCoreApplication::setOrganizationName("HUST-CS");
    QCoreApplication::setApplicationName("FlyBird");   // 影响存档路径
    ...
}
```

否则 `QStandardPaths::AppDataLocation` 会退化为通用目录，存档路径不符合 SRS 6.1。

---

## 三、接到 Game 里（最小改动示例）

改造前的 `Game::gameLoop()`（原型）：

```cpp
bird->updatePosition();
if (pipes.isEmpty() || pipes.last()->x() < 200) { /* new Pipe */ }
for (...) { pipe->movePipe(); if (bird->collidesWithItem(pipe)) { /* over */ } ... }
```

改造后：

```cpp
void Game::gameLoop()
{
    const qreal dt = 1.0 / 60.0;              // 由定时器决定，见指南"帧率耦合"

    bird->updatePosition(dt);                 // 刘一霖负责（B-01/B-02/B-03）

    // 1) 管道推进 + 计分
    const int passed = m_pipes.advance(dt, bird->x());
    if (passed > 0) {
        m_score.addPassed(passed);
        m_audio.play(AudioManager::Sfx::Score);
    }

    // 2) 碰撞
    const auto hit = CollisionResolver::check(bird, m_pipes.obstacles(), Stage::PlayableBottom);
    if (hit.type != CollisionResolver::HitType::None) {
        onGameOver();
    }
}

void Game::onGameOver()
{
    m_timer->stop();
    m_audio.play(AudioManager::Sfx::Hit);

    const bool newBest = m_score.submitRound(m_difficulty);
    SaveManager::recordRound(m_save, m_score.score(), DifficultyConfig::keyOf(m_difficulty));
    m_save.highScore = m_score.highScore();
    m_save.settings.difficulty = DifficultyConfig::keyOf(m_difficulty);

    QString error;
    if (!m_saveManager.save(m_save, &error)) {
        qWarning() << "[Save] 保存失败：" << error;   // 不弹框、不崩溃
    }

    emit gameOver(m_score.score(), m_score.highScore(), newBest);  // 交给结算界面
}
```

---

## 四、依赖与约定

- Qt 版本：Qt 5.15 / Qt 6.x 均可（用到的都是长期稳定 API）。
- C++ 标准：项目统一使用 C++17（`flyBrid.pro` 的 `CONFIG += c++17`）。
- `PipeManager` 负责 `new/delete` 场景中的 `Obstacle`；`Game` **不要**再自己 `delete` 管道。
- 重开一局只需 `m_pipes.reset(scene, DifficultyConfig::forLevel(level))`。
- 调用 `m_pipes.clear()` 之后再销毁 `QGraphicsScene`（或在 `Game` 析构中先 `clear()`）。

---

## 五、自测（不启动界面也能验）

| 验证点 | 做法 | 预期 |
| :--- | :--- | :--- |
| 难度数值 | `DifficultyConfig::forLevel(Difficulty::Hard).gap` | `150` |
| 高度区间 | 普通难度连续取 1000 次 `randomTopHeight()` | 全部落在 `[80, 300]` |
| 计分不重复 | 同一 `PipePair` 调两次 `advance()` 后检查 `hasPassed()` | 只加 1 分 |
| 存档往返 | `save(d)` 再 `load()` | 各字段与 `d` 完全一致 |
| 篡改检测 | 手动把 json 里 `high_score` 改成 99999 | `load()` 返回 `ok=false` + 默认数据 |
| 缺文件 | 删除存档后 `load()` | `ok=true` + 默认数据（首次运行） |
| 缺失音效 | 不提供 wav | 程序正常运行，仅 `qWarning` |