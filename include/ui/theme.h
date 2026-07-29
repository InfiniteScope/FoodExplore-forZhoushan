// FoodExplorer - 主题系统（浅色 / 深色）
// 所有 UI 组件通过 theme::Current() 读取颜色。
// 通过 theme::Toggle() 切换主题。

#pragma once
#include "raylib.h"

namespace theme {

struct Theme {
    // 背景
    Color bg_dark;
    Color bg_card;
    Color bg_card_hover;
    Color bg_panel;
    Color bg_inset;
    Color bg_overlay;

    // 强调色（低饱和度金色）
    Color accent;
    Color accent_dim;
    Color accent_glow;
    Color accent_soft;

    // 文字
    Color text_primary;
    Color text_secondary;
    Color text_dim;
    Color text_accent;

    // 语义色
    Color user_pos;
    Color marker;
    Color marker_sel;
    Color marker_hov;
    Color border;
    Color border_dim;
    Color divider;
    Color success;
    Color warning;
    Color danger;

    // 评分星星
    Color star_filled;
    Color star_empty;

    // 地图叠加色
    Color map_overlay;
    Color map_base;
};

// 预定义主题
extern const Theme kDark;
extern const Theme kLight;

// 当前主题指针
extern const Theme* g_current;

inline const Theme& Current() { return *g_current; }

// 切换浅色/深色主题
void Toggle();
bool IsDark();

// 持久化：读取 / 保存主题偏好到 data/theme.txt
void Load();   // 启动时调用，默认浅色
void Save();   // 退出时调用

// 工具函数：替换透明度
inline Color WithAlpha(Color c, unsigned char a) {
    return {c.r, c.g, c.b, a};
}

} // namespace theme
