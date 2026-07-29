// FoodExplorer - 外框实现：顶部栏、左侧导航栏、底部状态栏

#include "ui/chrome.h"
#include "ui/layout.h"
#include "ui/theme.h"
#include "ui/widgets.h"
#include "ui/font_manager.h"
#include "ui/win_api.h"
#include "raylib.h"
#include <cstring>
#include <cmath>

namespace chrome {

static NavPage g_current = NavPage::Home;
static char    g_status[128] = "就绪";
static Rectangle g_themeBtnRect = {0, 0, 0, 0};
static Texture2D g_appIcon = {0};

struct NavItem {
    NavPage page;
    int       iconId;
    const char* label;
};

static const NavItem kNavItems[] = {
    { NavPage::Home,       0, "地图" },
    { NavPage::Filter,     1, "筛选" },
    { NavPage::Favorites,  2, "收藏" },
    { NavPage::Ranking,    3, "排行" },
    { NavPage::Recommend,  4, "推荐" },
    { NavPage::Route,      5, "规划" },
    { NavPage::Settings,   6, "设置" },
};
constexpr int kNavCount = (int)NavPage::Count;

void Init() {
    g_current = NavPage::Home;
    g_appIcon = LoadTexture("resources/app_icon.png");
}

NavPage Update() {
    // 主题切换按钮点击区域（在此计算以匹配 DrawTop 的绘制位置）
    int topH = layout::TOP_H;
    int topW = layout::TopW();
    int topY = layout::TopY();
    float btnSize = 28;
    float btnX = (float)topW - btnSize - layout::PAD;
    float btnY = topY + (topH - btnSize) / 2.0f;
    g_themeBtnRect = {btnX, btnY, btnSize, btnSize};

    Vector2 mouse = GetMousePosition();
    bool over = CheckCollisionPointRec(mouse, g_themeBtnRect);
    if (over && IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
        theme::Toggle();
    }

    return g_current;
}

void DrawTop() {
    int topH = layout::TOP_H;
    int topW = layout::TopW();
    int topY = layout::TopY();

    DrawRectangle(0, topY, topW, topH, theme::Current().bg_panel);
    DrawLineEx({0, (float)(topY + topH)}, {(float)topW, (float)(topY + topH)}, 1.0f, theme::Current().border);

    // 左侧：应用名称
    widgets::DrawStr("舟山美食智能推荐系统-FoodExplorer", 18, topY + 18, fontmgr::Size(16), theme::Current().text_primary);

    // 主题切换按钮（右上角）
    {
        float btnX = g_themeBtnRect.x;
        float btnY = g_themeBtnRect.y;
        float btnSize = g_themeBtnRect.width;
        Vector2 mouse = GetMousePosition();
        bool over = CheckCollisionPointRec(mouse, g_themeBtnRect);
        Color btnBg = over ? theme::Current().bg_card_hover : theme::Current().bg_inset;
        DrawRectangleRounded(g_themeBtnRect, 0.4f, 6, btnBg);
        DrawRectangleRoundedLinesEx(g_themeBtnRect, 0.4f, 6, 1.0f,
            over ? theme::Current().accent_dim : theme::Current().border);

        float cx = btnX + btnSize / 2.0f;
        float cy = btnY + btnSize / 2.0f;
        if (theme::IsDark()) {
            // 月牙
            DrawCircle(cx + 2, cy, 7, theme::Current().accent);
            DrawCircle(cx + 5, cy - 2, 6, theme::Current().bg_panel);
        } else {
            // 太阳：中心圆 + 8 条射线
            DrawCircle(cx, cy, 5, theme::Current().accent);
            for (int i = 0; i < 8; i++) {
                float ang = i * (PI / 4.0f);
                float x1 = cx + cosf(ang) * 8.0f;
                float y1 = cy + sinf(ang) * 8.0f;
                float x2 = cx + cosf(ang) * 11.0f;
                float y2 = cy + sinf(ang) * 11.0f;
                DrawLineEx({x1, y1}, {x2, y2}, 1.5f, theme::Current().accent_dim);
            }
        }
    }

    widgets::DrawStrRight(g_status, topW - layout::PAD - 36, topY + 18, fontmgr::Size(14), theme::Current().text_secondary);
}

void DrawLeft() {
    int leftX = layout::LeftX();
    int leftY = layout::LeftY();
    int leftW = layout::LEFT_W;
    int leftH = layout::LeftH();

    DrawRectangle(leftX, leftY, leftW, leftH, theme::Current().bg_panel);
    DrawLineEx({(float)leftW, (float)leftY},
               {(float)leftW, (float)leftY + leftH},
                1.0f, theme::Current().border);

    for (int i = 0; i < kNavCount; i++) {
        Rectangle r = {
            (float)layout::NAV_BTN_X,
            (float)(layout::NAV_BTN_Y0 + i * (layout::NAV_BTN_SIZE + layout::NAV_BTN_GAP)),
            (float)layout::NAV_BTN_SIZE,
            (float)layout::NAV_BTN_SIZE
        };
        bool selected = (g_current == kNavItems[i].page);
        if (widgets::IconButton(r, kNavItems[i].iconId, kNavItems[i].label, selected)) {
            g_current = kNavItems[i].page;
        }
    }
}

void DrawBottom(const char* hint) {
    int bottomY = layout::BottomY();
    int bottomW = layout::BottomW();

    DrawRectangle(0, bottomY, bottomW, layout::BOTTOM_H, theme::Current().bg_panel);
    DrawLineEx({0, (float)bottomY}, {(float)bottomW, (float)bottomY}, 1.0f, theme::Current().border);
    widgets::DrawStr(hint, layout::PAD, bottomY + 9, fontmgr::Size(13), theme::Current().text_secondary);
}

NavPage CurrentPage() { return g_current; }

void SetStatus(const char* text) {
    std::strncpy(g_status, text, sizeof(g_status) - 1);
    g_status[sizeof(g_status) - 1] = '\0';
}

void SetPage(NavPage page) {
    g_current = page;
}

// --- 自定义标题栏 ---

TitleBarAction UpdateTitleBar() {
#ifdef _WIN32
    int w = layout::ScreenW();
    int h = layout::TITLE_BAR_H;
    int btnW = 46;
    int btnX = w - 3 * btnW;

    Vector2 mouse = GetMousePosition();
    Rectangle titleR = {0, 0, (float)(btnX - 1), (float)h};
    Rectangle minR = {(float)(btnX), 0, (float)btnW, (float)h};
    Rectangle maxR = {(float)(btnX + btnW), 0, (float)btnW, (float)h};
    Rectangle closeR = {(float)(btnX + 2 * btnW), 0, (float)btnW, (float)h};

    void* hwnd = GetWindowHandle();

    // 标题栏拖动（仅在非最大化时）
    if (CheckCollisionPointRec(mouse, titleR)) {
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            if (!WinApiIsWindowMaximized(hwnd)) {
                WinApiBeginDrag(hwnd);
            }
        }
    }
    if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
        WinApiUpdateDrag(hwnd);
    } else {
        WinApiEndDrag();
    }

    if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
        if (CheckCollisionPointRec(mouse, minR)) return TitleBarAction::Minimize;
        if (CheckCollisionPointRec(mouse, maxR)) return TitleBarAction::Maximize;
        if (CheckCollisionPointRec(mouse, closeR)) return TitleBarAction::Close;
    }
#endif
    return TitleBarAction::None;
}

void DrawTitleBar() {
    int w = layout::ScreenW();
    int h = layout::TITLE_BAR_H;
    DrawRectangle(0, 0, w, h, theme::Current().bg_panel);
    DrawLineEx({0, (float)h}, {(float)w, (float)h}, 1.0f, theme::Current().border);

    int iconH = h - 8;  // 图标高度比标题栏小8像素
    int iconW = iconH;  // 正方形
    if (g_appIcon.id != 0) {
        Rectangle src = {0, 0, (float)g_appIcon.width, (float)g_appIcon.height};
        Rectangle dst = {10, 4, (float)iconW, (float)iconH};
        DrawTexturePro(g_appIcon, src, dst, {0, 0}, 0.0f, WHITE);
    }
    int textX = 10 + iconW + 8;
    widgets::DrawStr("寻味山海", textX, 5, fontmgr::Size(14), theme::Current().text_primary);
    widgets::DrawStr("Flavor From Mount and Sea", textX, 18, fontmgr::Size(12), theme::Current().text_dim);

    int btnW = 46;
    int btnX = w - 3 * btnW;
    int btnH = h;

    // 最小化按钮（水平横线，居中）
    Rectangle minR = {(float)btnX, 0, (float)btnW, (float)btnH};
    bool hovMin = CheckCollisionPointRec(GetMousePosition(), minR);
    DrawRectangleRec(minR, hovMin ? theme::Current().bg_card_hover : BLANK);
    int minY = btnH / 2;
    DrawLineEx({(float)(btnX + 14), (float)minY},
               {(float)(btnX + btnW - 14), (float)minY},
               1.5f, theme::Current().text_primary);

    // 最大化 / 还原按钮
    Rectangle maxR = {(float)(btnX + btnW), 0, (float)btnW, (float)btnH};
    bool hovMax = CheckCollisionPointRec(GetMousePosition(), maxR);
    DrawRectangleRec(maxR, hovMax ? theme::Current().bg_card_hover : BLANK);
#ifdef _WIN32
    bool isMax = WinApiIsWindowMaximized(GetWindowHandle());
#else
    bool isMax = false;
#endif
    int cxB = btnX + btnW + btnW / 2;
    int cyB = btnH / 2;
    if (isMax) {
        // 还原图标：两个重叠矩形
        DrawRectangleLines(cxB - 5, cyB - 4, 8, 7, theme::Current().text_primary);
        DrawRectangleLines(cxB - 3, cyB - 2, 8, 7, theme::Current().text_primary);
    } else {
        // 最大化图标：一个矩形
        DrawRectangleLines(cxB - 5, cyB - 4, 10, 8, theme::Current().text_primary);
    }

    // 关闭按钮
    Rectangle closeR = {(float)(btnX + 2 * btnW), 0, (float)btnW, (float)btnH};
    bool hovClose = CheckCollisionPointRec(GetMousePosition(), closeR);
    Color closeBg = hovClose ? (Color){220, 80, 80, 255} : BLANK;
    DrawRectangleRec(closeR, closeBg);
    int cX = btnX + 2 * btnW + btnW / 2;
    int cY = btnH / 2;
    Color xCol = hovClose ? WHITE : theme::Current().text_primary;
    DrawLineEx({(float)(cX - 4), (float)(cY - 4)}, {(float)(cX + 4), (float)(cY + 4)}, 1.5f, xCol);
    DrawLineEx({(float)(cX + 4), (float)(cY - 4)}, {(float)(cX - 4), (float)(cY + 4)}, 1.5f, xCol);
}

} // namespace chrome
