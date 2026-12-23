#ifndef FLYBIRD_STAGECONSTANTS_H
#define FLYBIRD_STAGECONSTANTS_H

#include <QtGlobal>

namespace Stage {

// --- 画布与地面 -------------------------------------------------------------
constexpr int SceneWidth     = 400;   // 逻辑画布宽（宽度基准）
constexpr int SceneHeight    = 600;   // 逻辑画布高（高度基准）
constexpr int GroundHeight   = 40;    // 底部地面层高度
constexpr int PlayableBottom = SceneHeight - GroundHeight;   // 560：触地判定线

// --- 小鸟 -------------------------------------------------------------------
constexpr qreal BirdX      = 100.0;   // 小鸟恒定水平位置（距左边界 25%）
constexpr int   BirdWidth  = 40;
constexpr int   BirdHeight = 40;

// --- 管道 -------------------------------------------------------------------
// 素材 pipe-green.png 原始尺寸为 52 x 320。取 52 作为逻辑宽度可保证"横向零拉伸"，
// 也同时满足 SRS 4.2.3 允许的"50 或标准 52"。
constexpr int PipeWidth      = 52;
constexpr int PipeSpawnX     = SceneWidth;      // 400：从右侧边缘生成
constexpr int PipeSpacing    = 220;             // 相邻两组管道的水平间距
constexpr int PipeMinVisible = 80;              // 上下柱体最小可见高度（SRS 4.2.3）

} // namespace Stage

#endif // FLYBIRD_STAGECONSTANTS_H