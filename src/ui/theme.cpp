// FoodExplorer - 主题调色板定义与切换实现

#include "ui/theme.h"
#include <cstdio>
#include <cstring>

namespace theme {

const Theme kDark = {
    // 背景
    { 38,  42,  62, 255},  // bg_dark
    { 55,  59,  86, 255},  // bg_card
    { 68,  72, 100, 255},  // bg_card_hover
    { 48,  52,  76, 255},  // bg_panel
    { 32,  36,  54, 255},  // bg_inset
    { 18,  22,  36, 200},  // bg_overlay

    // 强调色（金色系）
    {210, 178,  90, 255},  // accent
    {175, 148,  75, 255},  // accent_dim
    {210, 178,  90,  70},  // accent_glow
    {210, 178,  90,  35},  // accent_soft

    // 文字
    {240, 236, 225, 255},  // text_primary
    {180, 178, 168, 255},  // text_secondary
    {125, 123, 115, 255},  // text_dim
    {230, 200, 110, 255},  // text_accent

    // 语义色
    {133, 180, 145, 255},  // user_pos
    {210, 178,  90, 255},  // marker
    {245, 210, 120, 255},  // marker_sel
    {230, 200, 110, 230},  // marker_hov
    { 72,  76,  98, 255},  // border
    { 58,  62,  82, 255},  // border_dim
    { 65,  69,  90, 255},  // divider
    {133, 180, 145, 255},  // success
    {230, 170,  90, 255},  // warning
    {215, 100, 100, 255},  // danger

    // 评分星星
    {230, 190, 100, 255},  // star_filled
    { 85,  88, 108, 255},  // star_empty

    // 地图
    { 35,  42,  68,  75},  // map_overlay
    {120, 155, 185, 255},  // map_base
};

const Theme kLight = {
    // 背景
    {240, 242, 245, 255},  // bg_dark
    {255, 255, 255, 255},  // bg_card
    {245, 247, 250, 255},  // bg_card_hover
    {232, 235, 240, 255},  // bg_panel
    {218, 222, 228, 255},  // bg_inset
    { 40,  45,  55, 160},  // bg_overlay

    // 强调色（浅色背景下更深的金色）
    {195, 150,  50, 255},  // accent
    {165, 125,  40, 255},  // accent_dim
    {195, 150,  50,  60},  // accent_glow
    {195, 150,  50,  25},  // accent_soft

    // 文字
    { 30,  32,  38, 255},  // text_primary
    { 90,  92,  98, 255},  // text_secondary
    {150, 152, 158, 255},  // text_dim
    {175, 130,  35, 255},  // text_accent

    // 语义色
    { 80, 160,  95, 255},  // user_pos
    {195, 150,  50, 255},  // marker
    {215, 170,  60, 255},  // marker_sel
    {205, 160,  55, 230},  // marker_hov
    {200, 205, 215, 255},  // border
    {220, 225, 232, 255},  // border_dim
    {210, 215, 222, 255},  // divider
    { 80, 160,  95, 255},  // success
    {210, 150,  50, 255},  // warning
    {200,  80,  80, 255},  // danger

    // 评分星星
    {215, 170,  60, 255},  // star_filled
    {200, 205, 215, 255},  // star_empty

    // 地图（浅色主题：柔和暖色调叠加层）
    {255, 250, 240,  40},  // map_overlay
    {200, 220, 235, 255},  // map_base
};

const Theme* g_current = &kLight;  // 默认浅色主题

void Toggle() {
    g_current = (g_current == &kDark) ? &kLight : &kDark;
}

bool IsDark() {
    return g_current == &kDark;
}

static const char* kThemeFile = "data/theme.txt";

void Load() {
    FILE* f = std::fopen(kThemeFile, "r");
    if (!f) return;
    char buf[16] = {};
    std::fscanf(f, "%15s", buf);
    std::fclose(f);
    if (std::strcmp(buf, "dark") == 0) g_current = &kDark;
    else g_current = &kLight;
}

void Save() {
    FILE* f = std::fopen(kThemeFile, "w");
    if (!f) return;
    std::fprintf(f, "%s\n", IsDark() ? "dark" : "light");
    std::fclose(f);
}

} // namespace theme
