// FoodExplorer - UI 组件实现

#include "ui/widgets.h"
#include "ui/theme.h"
#include "ui/font_manager.h"
#include <cmath>
#include <algorithm>
#include <cstdio>

namespace widgets {

// --- 文本辅助函数 ---
void DrawStr(const char* text, int x, int y, int size, Color color) {
    const Font& f = fontmgr::Get();
    DrawTextEx(f, text, {(float)x, (float)y}, (float)size, 1.0f, color);
}

void DrawStr(const std::string& text, int x, int y, int size, Color color) {
    DrawStr(text.c_str(), x, y, size, color);
}

void DrawStrRight(const char* text, int x, int y, int size, Color color) {
    int w = TextWidth(text, size);
    DrawStr(text, x - w, y, size, color);
}

void DrawStrCenter(const char* text, int x, int y, int w, int h, int size, Color color) {
    int tw = TextWidth(text, size);
    int th = size;
    DrawStr(text, x + (w - tw) / 2, y + (h - th) / 2, size, color);
}

int TextWidth(const char* text, int size) {
    const Font& f = fontmgr::Get();
    Vector2 sz = MeasureTextEx(f, text, (float)size, 1.0f);
    return (int)sz.x;
}

// --- 卡片 & 面板 ---
void DrawCard(Rectangle r, Color fill, Color border, float roundness) {
    DrawRectangleRounded(r, roundness, 8, fill);
    DrawRectangleRoundedLinesEx(r, roundness, 8, 1.5f, border);
}

void DrawCardShadow(Rectangle r, Color fill, Color border, float roundness, int shadow) {
    // 投影：多层向下偏移的半透明圆角矩形
    for (int i = shadow; i > 0; i--) {
        Rectangle s = {r.x, r.y + (float)i, r.width, r.height};
        Color sc = {0, 0, 0, (unsigned char)(40 - i * 5)};
        DrawRectangleRounded(s, roundness, 8, sc);
    }
    DrawCard(r, fill, border, roundness);
}

// --- 按钮 ---
bool Button(Rectangle r, const char* label, int fontSize) {
    Vector2 mouse = GetMousePosition();
    bool hov = CheckCollisionPointRec(mouse, r);
    bool pressed = hov && IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    bool clicked = hov && IsMouseButtonReleased(MOUSE_BUTTON_LEFT);

    Color fill = pressed ? theme::Current().bg_card_hover : (hov ? theme::Current().bg_card_hover : theme::Current().bg_inset);
    Color border = hov ? theme::Current().accent : theme::Current().border;
    Color textCol = hov ? theme::Current().text_accent : theme::Current().text_primary;

    DrawCard(r, fill, border, 0.15f);
    DrawStrCenter(label, (int)r.x, (int)r.y, (int)r.width, (int)r.height, fontSize, textCol);
    return clicked;
}

bool IconButton(Rectangle r, int iconId, const char* label, bool selected) {
    Vector2 mouse = GetMousePosition();
    bool hov = CheckCollisionPointRec(mouse, r);
    bool pressed = hov && IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    bool clicked = hov && IsMouseButtonReleased(MOUSE_BUTTON_LEFT);

    Color fill = selected ? theme::Current().accent_soft
               : pressed  ? theme::Current().bg_card_hover
               : hov      ? theme::Current().bg_card_hover
                          : theme::Current().bg_panel;
    Color border = selected ? theme::Current().accent : (hov ? theme::Current().accent_dim : theme::Current().border_dim);
    Color iconCol = selected ? theme::Current().accent : (hov ? theme::Current().text_accent : theme::Current().text_secondary);

    DrawCard(r, fill, border, 0.2f);

    // 图标在按钮上部，高度比例降低使图标整体下移
    Rectangle iconR = { r.x, r.y, r.width, r.height * 0.58f };
    DrawNavIcon(iconId, iconR, iconCol);

    // 标签在按钮底部，字号跟随全局字体缩放
    int labelH = fontmgr::Size(14);
    Rectangle labelR = { r.x, r.y + r.height - labelH - 2, r.width, (float)labelH };
    DrawStrCenter(label, (int)labelR.x, (int)labelR.y, (int)labelR.width, (int)labelR.height,
                  fontmgr::Size(11), selected ? theme::Current().accent : theme::Current().text_secondary);

    return clicked;
}

// --- 地图标记 ---
void DrawMapPin(float cx, float cy, float radius, Color fill, Color outline, Color center) {
    // 水滴/图钉形状：圆形头部 + 向下的三角形尖端
    float headR = radius * 0.85f;
    float pointLen = radius * 1.4f;

    // 先画尖端（填充三角形）
    Vector2 p1 = {cx, cy + pointLen};
    Vector2 p2 = {cx - headR * 0.8f, cy};
    Vector2 p3 = {cx + headR * 0.8f, cy};
    DrawTriangle(p1, p2, p3, fill);

    // 头部圆圈
    DrawCircle((int)cx, (int)cy, headR, fill);
    DrawCircleLines((int)cx, (int)cy, headR, outline);

    // 内部高光点
    DrawCircle((int)cx, (int)cy, headR * 0.35f, center);
}

// --- 导航图标（使用 Material Icons 图标字体） ---
// 图标 ID 与左侧导航栏顺序（NavPage）一一对应：
//   0=地图, 1=筛选, 2=收藏, 3=排行, 4=推荐, 5=路径, 6=设置
// 若图标字体未加载，则不绘制，避免显示乱码豆腐块。
void DrawNavIcon(int iconId, Rectangle r, Color color) {
    static const char* kIcons[] = {
        "\xEE\x95\x9B",       // U+E55B  map
        "\xEE\xA2\xB6",       // U+E8B6  search
        "\xEE\xA1\xBE",       // U+E87E  favorite_border
        "\xEF\x88\x8C",       // U+F20C  leaderboard
        "\xEE\xA0\xB8",       // U+E838  star
        "\xEE\x94\xB0",       // U+E530  directions
        "\xEE\xA2\xB8",       // U+E8B8  settings
    };
    if (iconId < 0 || iconId >= (int)(sizeof(kIcons) / sizeof(kIcons[0]))) return;

    const Font& iconFont = fontmgr::GetIconFont();
    if (iconFont.texture.id == 0) return;

    // 图标大小随按钮和全局字体缩放变化
    int baseSize = (int)(r.height * 0.55f);
    int iconSize = fontmgr::Size(baseSize);
    iconSize = std::max(12, iconSize);

    const char* iconText = kIcons[iconId];
    Vector2 sz = MeasureTextEx(iconFont, iconText, (float)iconSize, 1.0f);
    float x = r.x + (r.width - sz.x) / 2.0f;
    // 在区域内垂直居中后整体下移 2px，视觉更稳重
    float y = r.y + (r.height - sz.y) / 2.0f + 2.0f;
    DrawTextEx(iconFont, iconText, {x, y}, (float)iconSize, 1.0f, color);
}

// --- 评分星星 ---
static void DrawSingleStar(float cx, float cy, float rOut, float rIn, Color c) {
    Vector2 outer[5], inner[5];
    for (int i = 0; i < 5; i++) {
        float aOut = i * 2.0f * PI / 5.0f - PI / 2.0f;
        float aIn  = aOut + PI / 5.0f;
        outer[i] = {cx + cosf(aOut) * rOut, cy + sinf(aOut) * rOut};
        inner[i] = {cx + cosf(aIn)  * rIn,  cy + sinf(aIn)  * rIn};
    }
    for (int i = 0; i < 5; i++) {
        int next = (i + 1) % 5;
        DrawTriangle(outer[i], inner[i], outer[next], c);
        DrawTriangle(inner[i], inner[next], outer[next], c);
    }
}

void DrawStars(float rating, int x, int y, int starSize, int maxStars) {
    // 根据评分（0.0~5.0）绘制填充/空心星星
    // 当评分达到该位置至少 0.5 时，该星星为填充状态
    for (int i = 0; i < maxStars; i++) {
        bool filled = (rating - i >= 0.5f);
        Color c = filled ? theme::Current().star_filled : theme::Current().star_empty;
        float cx = x + i * (starSize + 3) + starSize / 2.0f;
        float cy = y + starSize / 2.0f;
        DrawSingleStar(cx, cy, starSize / 2.0f, starSize * 0.42f / 2.0f, c);
    }
}

int DrawStarRating(float rating, int x, int y, int starSize, int maxStars) {
    DrawStars(rating, x, y, starSize, maxStars);
    int starsW = maxStars * (starSize + 3);
    char buf[16];
    std::snprintf(buf, sizeof(buf), "%.1f", rating);
    DrawStr(buf, x + starsW + 6, y + (starSize - starSize) / 2 + 1, starSize, theme::Current().text_secondary);
    return x + starsW + 6 + TextWidth(buf, starSize) + 4;
}

// --- 开关按钮 ---
bool ToggleButton(Rectangle r, const char* label, bool selected, int fontSize) {
    Vector2 mouse = GetMousePosition();
    bool hov = CheckCollisionPointRec(mouse, r);
    bool clicked = hov && IsMouseButtonReleased(MOUSE_BUTTON_LEFT);

    Color fill = selected ? theme::Current().accent
                : hov     ? theme::Current().bg_card_hover
                          : theme::Current().bg_inset;
    Color border = selected ? theme::Current().accent_dim : theme::Current().border;
    Color textCol = selected ? theme::Current().bg_dark : (hov ? theme::Current().text_accent : theme::Current().text_primary);

    DrawCard(r, fill, border, 0.2f);
    DrawStrCenter(label, (int)r.x, (int)r.y, (int)r.width, (int)r.height, fontSize, textCol);
    return clicked;
}

// --- 滑动条 ---
float Slider(Rectangle r, float min, float max, float value) {
    Vector2 mouse = GetMousePosition();
    bool held = IsMouseButtonDown(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(mouse, r);

    DrawRectangleRounded(r, 0.5f, 6, theme::Current().bg_inset);
    float t = (value - min) / (max - min);
    t = std::max(0.0f, std::min(1.0f, t));
    float fillW = t * r.width;
    DrawRectangleRounded({r.x, r.y, fillW, r.height}, 0.5f, 6, theme::Current().accent_dim);

    if (held) {
        float mx = mouse.x - r.x;
        t = std::max(0.0f, std::min(1.0f, mx / r.width));
        value = min + t * (max - min);
    }
    return value;
}

// --- 组合框 ---
bool ComboBox(Rectangle r, const std::vector<std::string>& items, int& selected, int fontSize) {
    bool changed = false;
    Vector2 mouse = GetMousePosition();
    bool hov = CheckCollisionPointRec(mouse, r);
    bool clicked = hov && IsMouseButtonReleased(MOUSE_BUTTON_LEFT);

    DrawCard(r, theme::Current().bg_inset, hov ? theme::Current().accent_dim : theme::Current().border, 0.15f);
    if (selected >= 0 && selected < (int)items.size()) {
        DrawStr(items[selected].c_str(), (int)r.x + 8, (int)r.y + (int)(r.height - fontSize) / 2, fontSize, theme::Current().text_primary);
    }
    // 简单箭头
    DrawTriangle({r.x + r.width - 16, r.y + r.height / 2 - 3},
                 {r.x + r.width - 10, r.y + r.height / 2 - 3},
                 {r.x + r.width - 13, r.y + r.height / 2 + 3},
                 theme::Current().text_dim);

    static bool open = false;
    static int openOwner = 0;
    if (clicked) { open = !open; openOwner = (int)(uintptr_t)&selected; }
    else if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT) && open && openOwner == (int)(uintptr_t)&selected) {
        // 点击外部则关闭
        if (!hov) open = false;
    }

    if (open && openOwner == (int)(uintptr_t)&selected) {
        float itemH = r.height;
        Rectangle listR = {r.x, r.y + r.height, r.width, itemH * (float)items.size()};
        DrawRectangleRec(listR, theme::Current().bg_card);
        DrawRectangleLines((int)listR.x, (int)listR.y, (int)listR.width, (int)listR.height, theme::Current().border);
        for (size_t i = 0; i < items.size(); i++) {
            Rectangle itemR = {r.x, r.y + r.height + i * itemH, r.width, itemH};
            bool ihov = CheckCollisionPointRec(mouse, itemR);
            if (ihov) DrawRectangleRec(itemR, theme::Current().bg_card_hover);
            DrawStr(items[i].c_str(), (int)itemR.x + 8, (int)itemR.y + (int)(itemR.height - fontSize) / 2, fontSize,
                    ihov ? theme::Current().text_accent : theme::Current().text_primary);
            if (ihov && IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
                selected = (int)i;
                open = false;
                changed = true;
            }
        }
    }
    return changed;
}

// --- 自动换行文本 ---
void WrapText(const char* text, int x, int y, int maxW, int size, Color color) {
    std::string line;
    const char* p = text;
    int cy = y;
    while (*p) {
        const char* wordEnd = p;
        while (*wordEnd && *wordEnd != ' ' && *wordEnd != ' ') wordEnd++;
        std::string word(p, wordEnd);
        std::string test = line.empty() ? word : line + " " + word;
        if (TextWidth(test.c_str(), size) > maxW && !line.empty()) {
            DrawStr(line.c_str(), x, cy, size, color);
            cy += size + 4;
            line = word;
        } else {
            line = test;
        }
        p = wordEnd;
        while (*p == ' ') p++;
    }
    if (!line.empty()) DrawStr(line.c_str(), x, cy, size, color);
}

// --- 分割线 ---
void DrawHLine(int x, int y, int w, Color color) {
    DrawLineEx({(float)x, (float)y + 0.5f}, {(float)(x + w), (float)y + 0.5f}, 1.0f, color);
}

// --- 裁剪区域 ---
void PushClip(Rectangle r) {
    BeginScissorMode((int)r.x, (int)r.y, (int)r.width, (int)r.height);
}
void PopClip() {
    EndScissorMode();
}

} // namespace widgets
