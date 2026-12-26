# 桌面 FlyBird（FLYBIRD）

> 华中科技大学网络空间安全学院 · 《软件工程与项目管理》课程项目
>
> 一款受经典 Flappy Bird 启发的 2D 横版桌面休闲游戏，使用 **Qt 6 / C++17** 实现，配套完整的软件工程文档（需求规格说明书、面向对象分析、面向对象设计、测试报告、缺陷记录与项目管理材料）。

![Cross-platform CI](https://github.com/chenhaozhe07/FlyBird/actions/workflows/ci.yml/badge.svg)
![platform](https://img.shields.io/badge/platform-Windows%20%7C%20Linux%20%7C%20macOS-0078D6)
![Qt](https://img.shields.io/badge/Qt-6.x%20%2B%20C%2B%2B17-41CD52?logo=qt&logoColor=white)
![build](https://img.shields.io/badge/build-qmake-5A5A5A)
![docs](https://img.shields.io/badge/docs-SRS%20%C2%B7%20OOA%20%C2%B7%20OOD%20%C2%B7%20Test-orange)

---

## 目录

- [项目简介](#项目简介)
- [游戏截图](#游戏截图)
- [功能特性](#功能特性)
- [快速开始](#快速开始)
- [操作速查](#操作速查)
- [仓库结构](#仓库结构)
- [文档索引](#文档索引)
- [测试与缺陷修复](#测试与缺陷修复)
- [从源码构建](#从源码构建)
- [存档说明](#存档说明)
- [团队分工](#团队分工)

---

## 项目简介

**桌面 FlyBird** 是一款 2D 横版单人闯关游戏。玩家通过键盘或鼠标控制一只卡通小鸟不断向上扑翼，克服重力下落，穿过从右侧不断生成的上下成对管道；每安全穿过一组管道得 1 分，碰到管道或地面则本局结束，系统自动结算并保存历史最高分。

项目从一份 350 余行的 Qt 原型（`flyBrid`）出发，经过需求分析、面向对象分析与设计、重构编码、资源制作、两轮测试与缺陷修复，最终交付一个具备完整界面状态机、三档难度、音效反馈、得分记录与带完整性校验的本地存档的桌面应用。

- **最终版本**：V1.0（`src/` 目录为最终源码）
- **核心文档**：SRS V1.2、OOA V2.0、OOD V2.0、测试工作总结报告 V1.0
- **质量情况**：两轮测试共登记 12 项缺陷（BUG-001 ~ BUG-012），均已修复；`tests/selftest` 与 `tests/uitest` 自动化用例全部通过

> 完整的玩法说明、界面图解、常见问题与构建步骤见 **[游戏使用说明](docs/使用说明.md)**（在线 Markdown 版）或正式 Word 版 **[游戏用户手册](docs/07-用户手册/FLYBIRD_游戏用户手册.docx)**。

---

## 游戏截图

| 主菜单 | 游戏进行中 | 结算界面 |
| :---: | :---: | :---: |
| <img src="docs/screenshots/01-main-menu.png" width="230" alt="主菜单"> | <img src="docs/screenshots/03-playing.png" width="230" alt="游戏进行中"> | <img src="docs/screenshots/08-game-over.png" width="230" alt="结算界面"> |

| 暂停界面 | 游戏设置 | 得分记录 |
| :---: | :---: | :---: |
| <img src="docs/screenshots/04-paused.png" width="230" alt="暂停界面"> | <img src="docs/screenshots/05-settings.png" width="230" alt="游戏设置"> | <img src="docs/screenshots/06-records.png" width="230" alt="得分记录"> |

| 游戏帮助 | 关于我们（开发团队） | 待飞状态 |
| :---: | :---: | :---: |
| <img src="docs/screenshots/07-help.png" width="230" alt="游戏帮助"> | <img src="docs/screenshots/09-about.png" width="230" alt="关于我们"> | <img src="docs/screenshots/02-ready.png" width="230" alt="待飞状态"> |

---

## 功能特性

- **经典玩法**：重力 + 扑翼操作，小鸟三帧扑翼动画 + 随速度倾斜（−25° ~ +70°），滚动地面，随机管道间隙。
- **完整界面状态机**：主菜单（6 个功能按钮）→ 待飞 → 游戏中 → 暂停 → 结算，支持设置、得分记录、游戏帮助、**关于我们（开发团队分工展示）**面板，关闭面板后准确返回来源界面。
- **键鼠双输入**：`空格 / W / ↑ / 鼠标左键` 均可扑翼；屏蔽系统按键连发与双击漏响应；点击按钮、面板或画布外留白不会误触跳跃。
- **三档难度**：简单 / 普通 / 困难，管道间隙与移动速度不同；局中修改难度不会影响当前对局，**下一局生效**，并自动记住选择。
- **计分与本地存档**：历史最高分、分难度最高分、最近 10 局战绩；JSON 存档带加盐 SHA-256 校验与 `QSaveFile` 原子写入，存档损坏或被篡改时自动备份为 `.bad` 并回退默认数据。
- **音效系统**：扑翼、得分、碰撞三种短音效，音量 0% ~ 100% 调节，一键静音（`M` 或右上角喇叭按钮）。
- **桌面体验**：逻辑画布 400 × 600 与显示像素解耦，窗口可自由缩放 / 最大化并等比缩放居中；窗口失去焦点时自动暂停；死亡后 500 ms 防误触冷却。
- **自动化测试**：逻辑层测试 `tests/selftest` 与界面流程测试 `tests/uitest` 两套 Qt Test 程序。

---

## 快速开始

> 仓库只保留源码与文档，不包含编译产物（`.gitignore` 已排除 `build/`、`*.exe`、`*.o` 等）。可按下述任一方式运行：

### 方式一：Qt Creator（推荐）

1. 安装 **Qt 6.x**（需包含 Widgets、Multimedia 模块）与 MinGW 64-bit 构建套件。
2. 用 Qt Creator 打开 `src/flyBrid.pro`，选择构建套件后点击「运行」。
3. 生成的可执行文件为 `flyBrid.exe`，启动后进入主菜单。

### 方式二：一键脚本（Windows）

```bat
cd src
build_windows.bat
```

脚本会自动查找本机 `qmake` 与 `mingw32-make`（或 `nmake`），在 `src/build-windows/` 中编译，并调用 `windeployqt` 把 Qt 运行库复制到 exe 同目录。把 exe 所在整个文件夹复制到没有安装 Qt 的 Windows 电脑上也能直接运行。

```bat
:: 也可以手动指定 qmake 路径
build_windows.bat "D:\Qt\6.12.1\mingw_64\bin\qmake.exe"
```

### 第一次进入游戏

1. 主菜单点击 **开始游戏**（或直接按 `空格` / `Enter`）。
2. 进入「待飞」状态后，小鸟暂时悬停，屏幕下方提示「按 空格 / W / ↑ / 鼠标左键 起飞」。
3. 首次扑翼后正式开始：管道与地面开始滚动，小鸟受重力下落，持续扑翼穿过管道间隙即可得分。
4. 撞到管道或落地后进入 **GAME OVER** 结算页，等待 0.5 秒后可按 `空格` / `Enter` / `R` 或点击「重新开始」。

更详细的规则、界面说明与常见问题请阅读 **[docs/使用说明.md](docs/使用说明.md)**。

---

## 操作速查

| 场景 | 按键 / 操作 | 作用 |
| :--- | :--- | :--- |
| 主菜单 | 点击「开始游戏」，或 `空格` / `W` / `↑` / `Enter` / 画布左键 | 开始新一局（进入待飞状态） |
| 待飞状态 | `空格` / `W` / `↑` / 画布左键 | 首次起飞，正式激活重力与管道移动 |
| 游戏进行中 | `空格` / `W` / `↑` / 画布左键 | 向上扑翼一次（长按不连发） |
| 游戏进行中 / 暂停 | `P` 或右上角暂停/继续图标 | 暂停 / 继续 |
| 游戏进行中 / 暂停 | `Esc` | 进行中 → 暂停；暂停 → 继续 |
| 暂停 / 结算 | `R` | 重新开始一局（结算后 500 ms 内无效） |
| 结算界面 | `空格` / `Enter` / 画布左键，或「重新开始」按钮 | 重新开始（500 ms 冷却后） |
| 任意界面（无面板时） | `M` 或右上角喇叭图标 | 切换静音 / 恢复音效 |
| 任意界面（无面板时） | `1` / `2` / `3` | 快速切换难度为 简单 / 普通 / 困难（下一局生效） |
| 任意界面（无面板时） | `S` / `L` | 打开 游戏设置 / 得分记录 |
| 设置、记录、帮助面板 | `Esc`（帮助面板也可用 `Enter` / `空格` / 「返回」） | 关闭面板，返回来源界面 |
| 关于我们面板 | 点击主菜单「关于我们」进入；`Esc` / `Enter` / `空格` / 「返回」 | 查看 6 名成员角色分工；关闭返回主菜单（拦截其他按键，不穿透开局） |
| 结算界面 | `Esc` 或「返回主菜单」 | 返回主菜单 |
| 主菜单 | `Esc` 或「退出游戏」 | 退出游戏 |

> 注：待飞状态下 `Enter` 不触发起飞，请使用 `空格` / `W` / `↑` / 鼠标左键；`Enter` 用于主菜单开局与结算重开。

---

## 仓库结构

```text
.
├── .github/workflows/ci.yml        GitHub Actions 跨平台构建与测试流水线（Ubuntu 24.04 / macOS）
├── README.md                       项目主页（本文件）
├── docs/
│   ├── 使用说明.md                  完整游戏使用说明（玩法、界面、存档、FAQ、跨平台构建）
│   ├── screenshots/                最终版本界面截图（9 张，含“关于我们”团队界面）
│   ├── 01-需求规格说明书/           SRS V1.2（终版）
│   ├── 02-面向对象分析/             OOA V2.0
│   ├── 03-面向对象设计/             OOD V2.0
│   ├── 04-测试报告/                 测试工作总结报告、用例清单、缺陷详细报告、性能测试记录、测试工具清单
│   ├── 05-缺陷记录/                 软件缺陷记录表 V2.0、第二轮缺陷记录表
│   ├── 06-项目管理/                 角色分配表、WBS 排期表、SRS 章节评审认领表、原型重构交接清单
│   └── 07-用户手册/                 正式 Word 版《FLYBIRD_游戏用户手册.docx》与项目工作总结报告
└── src/                            最终源码（Qt 6 / C++17，qmake 工程）
    ├── flyBrid.pro                 工程文件（TARGET = flyBrid）
    ├── main.cpp                    程序入口、组织名/应用名与存档路径
    ├── game.h / game.cpp           主视图与状态调度（菜单、待飞、暂停、结算、输入、HUD）
    ├── bird.h / bird.cpp           小鸟实体与物理运动
    ├── uiwidgets.h / .cpp          按钮、滑动条、UI 命中判定
    ├── overlaypanel.h / .cpp       暂停 / 结算 / 帮助遮罩面板
    ├── settingspanel.h / .cpp      设置面板
    ├── aboutpanel.h / .cpp         “关于我们”开发团队信息面板
    ├── recordspanel.h / .cpp       得分记录面板
    ├── modules/                    可独立编译测试的玩法模块（modules.pri）
    ├── assets/                     图片与音效资源（通过 qrc.qrc 内嵌）
    ├── tests/                      selftest / uitest（C++ 自动化测试）
    ├── build_windows.bat           Windows 一键构建脚本（自动调用 windeployqt）
    ├── build_unix.sh               Linux / macOS 一键构建脚本（--with-tests 可构建测试）
    └── qrc.qrc                     资源清单
```

---

## 文档索引

| 阶段 | 文档 | 说明 |
| :--- | :--- | :--- |
| 使用 | [游戏使用说明](docs/使用说明.md) / [用户手册 Word 版](docs/07-用户手册/FLYBIRD_游戏用户手册.docx) | 面向玩家与验收者的完整说明（安装、操作表、规则、设置、存档、FAQ、跨平台构建） |
| 总结 | [项目工作总结报告](docs/07-用户手册/FLYBIRD_项目工作总结报告.docx) | 课程总结报告：执行偏差、工具、成果、经验、感想与建议 |
| 需求 | [需求规格说明书 V1.2](docs/01-需求规格说明书/FLYBIRD-需求规格说明书-V1.2.docx) | 终版 SRS（文档编号 FLYBIRD-SRS-001）；历史 V1.1 可在 Git 提交历史中查阅 |
| 分析 | [面向对象分析文档 V2.0](docs/02-面向对象分析/FLYBIRD_面向对象分析文档_V2.0.docx) | 用例模型、领域类图、对象行为与职责分配 |
| 设计 | [面向对象设计文档 V2.0](docs/03-面向对象设计/FLYBIRD_面向对象设计文档_V2.0.docx) | 最终架构、类设计、关键算法、设计偏差 D-01~D-13（历史 V1.0 可在 Git 提交历史中查阅） |
| 测试 | [测试工作总结报告](docs/04-测试报告/FLYBIRD_测试工作总结报告.docx) | 测试范围、方法、结果与结论（V1.0，李泽轩） |
| 测试 | [测试用例清单](docs/04-测试报告/FLYBIRD_测试用例清单.xlsx) | 15 条功能回归用例 + 6 条性能与环境用例 |
| 测试 | [缺陷详细报告](docs/04-测试报告/FLYBIRD_缺陷详细报告.xlsx) | 两轮 12 项缺陷的复现步骤、修复前后对比与最终状态 |
| 测试 | [性能测试记录](docs/04-测试报告/FLYBIRD_性能测试记录.xlsx) | 性能指标核对结果与原始采样模板 |
| 测试 | [测试工具清单及使用说明](docs/04-测试报告/FLYBIRD_测试工具清单及使用说明.docx) | PyAutoGUI、SikuliX、C++ 自动化测试程序、任务管理器 |
| 缺陷 | [软件缺陷记录表 V2.0](docs/05-缺陷记录/FLYBIRD_软件缺陷记录表_V2.0.xlsx) | 第一轮 BUG-001 ~ BUG-005 及开发侧修复复核记录 |
| 缺陷 | [第二轮缺陷记录表](docs/05-缺陷记录/FLYBIRD_第二轮缺陷记录表.xlsx) | 第二轮 BUG-006 ~ BUG-012 的隔离复测记录 |
| 管理 | [项目开发计划与 WBS 排期表](docs/06-项目管理/项目开发计划与WBS排期表.md) | 里程碑、任务分解与人员分工 |
| 管理 | [SRS 章节评审认领表](docs/06-项目管理/FlyBird_SRS章节评审认领表.xlsx) | 评审章节认领与评审记录 |
| 管理 | [项目角色分配表](docs/06-项目管理/桌面FlyBird游戏软件项目角色分配表.docx) | 6 人角色分工与核心职责 |
| 管理 | [原型代码问题与重构交接清单](docs/06-项目管理/flyBrid原型代码问题与重构交接清单.md) | 原型 7 项缺陷与 OOP 重构建议 |

---

## 测试与缺陷修复

- **测试周期**：2026-12-15 ~ 2026-12-22，Windows 11 + Qt 6 环境。
- **测试用例**：21 条（功能回归 15 条、性能与环境 6 条）。
- **缺陷情况**：两轮共登记 12 项缺陷，全部完成源码修复：

| 轮次 | 缺陷编号 | 主要问题 | 状态 |
| :--- | :--- | :--- | :--- |
| 第一轮（黑盒 / 手动） | BUG-001 ~ BUG-005 | 暂停后 R 无效、Enter 无法开局/重开、地面边界视觉不一致、音量条越界、鼠标快速连点漏响应 | 已修复 |
| 第二轮（逻辑隔离复测） | BUG-006 ~ BUG-012 | 成绩记入新难度、清空历史误清本局分数、退出设置/记录后自动继续、暂停按钮显示延迟、结算页丢失、重开冷却不一致、画布外留白触发跳跃 | 已修复 |

- **自动化测试**：`tests/selftest`（逻辑层 59 个检查点）与 `tests/uitest`（界面流程 70 个检查点，含 8 项“关于我们”断言，共 129 项）随源码提供，可在 Qt Creator 中打开对应 `.pro` 运行，或命令行 `qmake` + `make`（Windows 用 `mingw32-make`）后执行。

### 跨平台运行验证结果（实测）

借助 GitHub Actions（`ubuntu-24.04` 与 `macos-15-intel`）以及本机 Windows 11 对最新源码（含“关于我们”开发团队面板）做了真实构建与运行验证（最新 CI 运行：[Actions #51920530227](https://github.com/chenhaozhe07/FlyBird/actions/runs/51920530227)，状态 **success**，commit `147b80c`）：

| 平台 | 环境 | 验证内容与结果 |
| :--- | :--- | :--- |
| Windows 11（x86_64） | Qt 6.12.1 + MinGW 64-bit | 主程序、`selftest`、`uitest` 编译通过；真实桌面窗口模式下 `selftest` 退出码 `0`、`uitest` **70 / 70 全部 PASS**（含“关于我们”8 项断言），面板实拍中文与布局正常 |
| Linux（Ubuntu 24.04，x86_64） | Qt 6.8.3 + GCC | 主程序与测试编译通过；`selftest` 与 `uitest`（**70 项**，含“关于我们”团队信息测试段）断言全部通过（0 FAIL）；`QT_QPA_PLATFORM=offscreen` 启动主程序 5 秒正常存活、背景图正常加载 |
| macOS 15（Intel x86_64） | Qt 6.8.3 + Apple clang 17（Xcode 16.4 / SDK 15.5） | 主程序与测试编译通过；`selftest` 与 `uitest`（**70 项**）全部通过；5 秒冒烟启动正常；导出的界面 PNG 含新版 6 按钮主菜单，中文文字与布局显示正常 |
| macOS 实机（团队自有 Mac 真机） | 原生 macOS 桌面窗口（团队实机运行） | 项目收尾阶段团队借到一台 Mac 实机后，在原生 macOS 下**成功运行**，真实窗口与界面显示正常 |
| Linux 虚拟机（Mac 上的 VM Linux） | VM 虚拟机内安装的 Linux 系统（团队实机运行） | **2026-12-25 首次成功运行**（团队首次在 Linux 环境跑通窗口；12 月 24 日及之前团队均在 Windows 开发调试、未在本地 Linux 运行，12-23 的 Linux 结果为云端 CI 无头测试） |

> 注意事项：
> - 上表前两行 Linux/macOS 自动化测试为 GitHub 云端 runner（macOS CI 为 Intel x86_64）的 `offscreen` 无界面测试；后两行是团队后期借到 Mac 实机后的本地真实窗口运行（macOS 原生 + Mac 上 VM Linux 虚拟机，Linux 首次成功运行于 2026-12-25）。代码未使用平台专有 API，存档路径通过 `QStandardPaths` 自动适配。
> - macOS 若使用 macOS 26 / Xcode 26 SDK，请搭配适配该 SDK 的 Qt 版本：旧版 Qt 6.8.3 在 SDK 26 下会因头文件 `qyieldcpu.h` 的 `__yield` 声明问题编译失败（SDK 15 下 Qt 6.8.3 验证通过）。
> - 目前实机验证已确认能在窗口模式成功启动运行；长时连续游玩、音频设备切换与高分屏 DPI 缩放细节仍可在真机上继续观察。
- **设计偏差**：OOD V2.0 第 7 章如实记录了实现相对需求/设计的 13 项偏差（D-01 ~ D-13）：V2.0 已修复 D-01、D-02、D-04 ~ D-10（如补齐待飞态、主菜单五个入口、滚动地面层、Enter 键绑定、500 ms 重开冷却等）；剩余 D-11（未使用 `tr()` 国际化）、D-12（无结算奖牌与主题切换）、D-13（高分屏 DPI 未专项验证）为 P2 或待验证项，不影响 P0/P1 验收。

---

## 从源码构建

### 环境要求

| 项目 | 要求 |
| :--- | :--- |
| 操作系统 | Windows 10 / 11（64 位，课程验收平台）；Ubuntu 24.04、macOS（源码可编译运行） |
| 编译工具链 | Qt 6.x（Widgets、Multimedia 模块）、MinGW 64-bit 或 MSVC、qmake |
| C++ 标准 | C++17（`CONFIG += c++17`） |
| 已验证环境 | Windows 11 + Qt 6.12.1 / MinGW 64-bit（本机编译与测试通过）；Ubuntu 24.04 + Qt 6.8.3 / GCC（CI 通过）与 VM Linux 虚拟机实机运行（2026-12-25 首次跑通）；macOS 15 Intel + Qt 6.8.3（CI 通过）与团队 Mac 实机原生运行（均成功） |

### Qt Creator

1. 打开 `src/flyBrid.pro`；
2. 选择 Qt 6 构建套件，执行 qmake 后构建；
3. 运行，生成 `flyBrid.exe`。

若提示 `Unknown module(s) in QT: multimedia`，说明当前 Qt 未安装 Multimedia 模块：可在 `modules/modules.pri` 中让 `qtHaveModule(multimedia)` 自动降级（音效静默，不影响编译与玩法），或安装 Qt Multimedia 后重新执行 qmake。

### 命令行 / 一键脚本

```bat
cd src
build_windows.bat
```

- 脚本依次执行：查找 `qmake` → 查找 `mingw32-make` / `nmake` → `qmake flyBrid.pro CONFIG+=release` → 编译 → `windeployqt --release --compiler-runtime`；
- 产物位于 `src/build-windows/release/flyBrid.exe`（或 `build-windows/flyBrid.exe`），同目录已包含运行所需 Qt DLL，可整体拷贝分发。

### Linux / macOS 构建与测试

需要 Qt 6（Widgets + Multimedia）及对应平台工具链（Linux GCC / macOS Apple clang）。macOS 若使用 Xcode 26 / macOS 26 SDK，请使用兼容该 SDK 的 Qt 版本（旧版 Qt 6.8.3 头文件中的 `__yield` 与 SDK 26 不兼容）。

```bash
cd src
bash build_unix.sh --with-tests

# 运行主程序（Linux）
./build-unix/flyBrid
# 运行主程序（macOS）
open ./build-unix/flyBrid.app

# 运行自动化测试（无显示环境可加 QT_QPA_PLATFORM=offscreen）
QT_QPA_PLATFORM=offscreen ./build-selftest/selftest
QT_QPA_PLATFORM=offscreen ./build-uitest/uitest
```

### 运行自动化测试

在 Qt Creator 中分别打开 `src/tests/selftest.pro` 与 `src/tests/uitest.pro` 运行即可；命令行方式：

```bat
cd src\tests
qmake selftest.pro && mingw32-make
qmake uitest.pro  && mingw32-make
```

可执行文件位于 `debug\` 或 `release\` 子目录（取决于构建配置）。`selftest` 为无界面逻辑自测（返回码 0 表示全部通过），`uitest` 为界面流程自动化测试。

---

## 存档说明

- **路径**：由 `QStandardPaths::AppDataLocation`（组织名 `HUST-CS`、应用名 `FlyBird`）决定：
  - Windows：`%APPDATA%\HUST-CS\FlyBird\save_data.json`（即 `C://Users//<用户名>//AppData//Roaming//HUST-CS//FlyBird//save_data.json`）；
  - Linux：`~/.local/share/HUST-CS/FlyBird/save_data.json`；
  - macOS：`~/Library/Application Support/HUST-CS/FlyBird/save_data.json`。
- **内容**：`version`、`player_name`、`high_score`、`high_score_by_diff`（easy / normal / hard）、`history`（最近 10 局：分数、难度、UTC 时间戳）、`settings`（难度、音效开关、音量、主题、语言）以及 `checksum`。
- **完整性保护**：写入时对不含 `checksum` 的规范化 JSON 拼接固定盐值后计算 SHA-256；读取时若解析失败或校验不一致，游戏会把原文件另存为 `save_data.json.bad`，回退默认数据，并在主菜单显示「存档异常，已重置为默认数据」。
- **重置方法**：关闭游戏后删除 `save_data.json` 再启动即可恢复默认（难度普通、音效开、音量 70%、无历史记录）。也可以在游戏内「得分记录 → 清空记录」清空成绩。

---

## 团队分工

| 成员 | 角色 | 主要工作 |
| :--- | :--- | :--- |
| 陈昊哲 | 项目经理 / 需求负责人 | 需求规格说明书 SRS、项目计划与 WBS、SRS 章节评审组织、过程文档与交付汇总 |
| 仲雯 | OOP 架构师 / 资深开发 | 面向对象分析 OOA、面向对象设计 OOD、架构重构与模块划分 |
| 刘一霖 | 桌面端开发工程师 | 小鸟实体与物理、键鼠输入、界面状态切换、缺陷修复（BUG-001~005 等） |
| 田浩铭 | 桌面端开发工程师 | 管道、碰撞、计分、难度、音效、存档模块（`modules/`） |
| 周忠泽 | 资源设计师 | 小鸟 / 管道 / 背景 / 地面 / 界面素材、音效资源与资源清单 |
| 李泽轩 | 测试工程师 | 测试计划、测试用例、两轮测试执行、缺陷跟踪与测试总结报告 |

---

## 说明

- 本项目为课程学习与实践作品，文档与源码仅用于教学评审与学习交流。
- 游戏内图片与音效资源由团队成员整理与制作，界面图标均由代码矢量绘制（`uiwidgets.cpp`）。
- 如需反馈问题，欢迎在仓库提交 Issue。
