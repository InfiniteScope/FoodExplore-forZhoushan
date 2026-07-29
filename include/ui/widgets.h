// FoodExplorer - UI 组件：可复用的绘制原语
// 基于 raylib + fontmgr + theme 的高级绘制辅助函数。
// 通过这些辅助函数绘制的所有文本均使用加载的中文字体。

#pragma once
#include "raylib.h"
#include <string>
#include <vector>

namespace widgets {

// --- 文本辅助（使用中文字体）---
void DrawStr(const char* text, int x, int y, int size, Color color);
void DrawStr(const std::string& text, int x, int y, int size, Color color);

// 右对齐文本
void DrawStrRight(const char* text, int x, int y, int size, Color color);

// 区域内居中文本
void DrawStrCenter(const char* text, int x, int y, int w, int h, int size, Color color);

// 使用已加载字体测量文本宽度
int TextWidth(const char* text, int size);

// --- 卡片 & 面板 ---
// 带细边框的圆角矩形（无阴影）
void DrawCard(Rectangle r, Color fill, Color border, float roundness = 0.08f);

// 带投影的圆角矩形
void DrawCardShadow(Rectangle r, Color fill, Color border, float roundness = 0.08f, int shadow = 6);

// --- 按钮 ---
// 点击返回 true（左键在范围内释放时触发），绘制悬停/按下状态的圆角矩形
bool Button(Rectangle r, const char* label, int fontSize = 16);

// 图标按钮（正方形，在按钮内绘制几何导航图标 + 标签）
bool IconButton(Rectangle r, int iconId, const char* label, bool selected = false);

// --- 地图标记 ---
// 在 (cx, cy) 处以给定半径和颜色绘制现代风格地图图钉
void DrawMapPin(float cx, float cy, float radius, Color fill, Color outline, Color center);

// --- 导航图标（使用 Material Icons 图标字体） ---
// 在给定矩形内绘制小图标。图标 id 对应 NavPage 顺序
void DrawNavIcon(int iconId, Rectangle r, Color color);

// --- 评分星星 ---
// 根据评分（0.0 ~ 5.0）绘制填充/空心星星
void DrawStars(float rating, int x, int y, int starSize = 14, int maxStars = 5);
// 绘制星星评分 + 数值，返回最右侧 x 坐标
int DrawStarRating(float rating, int x, int y, int starSize = 14, int maxStars = 5);

// --- 开关按钮 ---
bool ToggleButton(Rectangle r, const char* label, bool selected, int fontSize = 13);

// --- 滑动条 ---
float Slider(Rectangle r, float min, float max, float value);

// --- 组合框 ---
bool ComboBox(Rectangle r, const std::vector<std::string>& items, int& selected, int fontSize = 13);

// --- 多行自动换行文本 ---
void WrapText(const char* text, int x, int y, int maxW, int size, Color color);

// --- 分割线 ---
void DrawHLine(int x, int y, int w, Color color);

// --- 裁剪区域 ---
// 推入一个裁剪区域，排除在 r 之外的绘制内容。与 PopClip() 配对使用
void PushClip(Rectangle r);
void PopClip();

} // namespace widgets
