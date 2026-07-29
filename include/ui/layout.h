// FoodExplorer - UI 布局（动态，窗口可缩放）
// 所有几何尺寸每帧根据当前屏幕尺寸计算。
// 强制最小窗口尺寸以保证 UI 可用性。
// 右侧面板宽度可通过拖拽左边缘调整。

#pragma once
#include "raylib.h"

namespace layout {

// 最小窗口尺寸（初始窗口的 1.5 倍为 1800x1200，最小尺寸同步放大）
constexpr int MIN_W = 1000;
constexpr int MIN_H = 700;

// 自定义标题栏高度
constexpr int TITLE_BAR_H = 32;

// 固定外框尺寸（标题栏下方的主顶部栏）
constexpr int TOP_H    = 56;
constexpr int BOTTOM_H = 36;
constexpr int LEFT_W   = 84;

// 右侧面板尺寸（动态，用户可拖拽调整）
constexpr int RIGHT_MIN_W = 300;
constexpr int RIGHT_MAX_W = 700;
constexpr int RIGHT_BASE_W = 400;

// 动态屏幕尺寸获取
inline int ScreenW() { return GetScreenWidth(); }
inline int ScreenH() { return GetScreenHeight(); }

inline int TopY()    { return TITLE_BAR_H; }
inline int TopW()    { return ScreenW(); }

inline int BottomY() { return ScreenH() - BOTTOM_H; }
inline int BottomW() { return ScreenW(); }

inline int LeftX()   { return 0; }
inline int LeftY()   { return TITLE_BAR_H + TOP_H; }
inline int LeftH()   { return ScreenH() - TITLE_BAR_H - TOP_H - BOTTOM_H; }

// 右侧面板宽度管理
int RightW();
void SetRightW(int w);

// 面板内容相对于基准宽度的缩放比例（基准宽 400px）
float PanelScale();
int Scaled(int value);

// 右侧面板拖拽调整大小：每帧在 UI 更新/绘制之前调用
// 返回 true 表示用户正在拖拽右侧面板边缘
bool UpdateRightPanelResize();
bool IsHoveringRightPanelEdge();

inline int RightX()  { return ScreenW() - RightW(); }
inline int RightY()  { return TITLE_BAR_H + TOP_H; }
inline int RightH()  { return ScreenH() - TITLE_BAR_H - TOP_H - BOTTOM_H; }

inline int MapX()    { return LEFT_W; }
inline int MapY()    { return TITLE_BAR_H + TOP_H; }
inline int MapW()    { return ScreenW() - LEFT_W - RightW(); }
inline int MapH()    { return ScreenH() - TITLE_BAR_H - TOP_H - BOTTOM_H; }

// 内边距 & 圆角
constexpr int PAD      = 12;
constexpr int RADIUS   = 8;

// 导航按钮尺寸（左侧导航栏纵向排列）
constexpr int NAV_BTN_SIZE = 56;
constexpr int NAV_BTN_GAP  = 10;
constexpr int NAV_BTN_X    = (LEFT_W - NAV_BTN_SIZE) / 2;
constexpr int NAV_BTN_Y0   = TITLE_BAR_H + TOP_H + PAD + 4;

} // namespace layout
