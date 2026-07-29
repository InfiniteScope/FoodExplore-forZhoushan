// FoodExplorer - 中文字体管理器
// 加载 SimHei（或回退 Microsoft YaHei）字体，配置精选 CJK 码位集合，
// 覆盖项目所有 UI 文本 + 数据文件字符（约 500 字符 + ASCII）。
// 必须在 InitWindow() 之后调用，因为 raylib 字体加载需要 OpenGL 上下文。
// 成功标准：中文汉字渲染时不出现豆腐块（缺失字形）

#pragma once
#include "raylib.h"

namespace fontmgr {

// 以指定像素大小加载中文字体，在 InitWindow() 后调用
// 成功返回 true，失败时 Get() 返回 raylib 默认字体
bool Load(int sizePx = 20);

// 获取已加载的字体，若未加载或失败则返回 GetFontDefault()
const Font& Get();

// 获取已加载的图标字体（Material Icons），用于左侧导航栏图标
const Font& GetIconFont();

// 卸载并重置，在 CloseWindow() 前调用
void Unload();

// --- 全局字体缩放（设置页面可调节） ---

// 获取当前字体缩放比例（默认 1.0）
float GetScale();

// 设置字体缩放比例并保存到 data/settings.txt
// scale 会被限制在 [0.7, 1.5] 范围内
void SetScale(float scale);

// 计算基础字号经过全局缩放后的实际字号（至少 7px）
int Size(int baseSize);

} // namespace fontmgr
