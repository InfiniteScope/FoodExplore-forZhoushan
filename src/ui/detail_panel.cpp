// FoodExplorer - 右侧详情面板实现
// 首页有两种模式：列表（可滚动卡片）和详情（完整信息 + 菜品）。
// 其他导航页面：筛选、收藏、排行、推荐、路线、设置

#include "ui/detail_panel.h"
#include "ui/layout.h"
#include "ui/theme.h"
#include "ui/widgets.h"
#include "ui/font_manager.h"
#include "ui/chrome.h"
#include "services/data_service.h"
#include "services/filter_service.h"
#include "services/favorites_service.h"
#include "services/history_service.h"
#include "services/ranking_service.h"
#include "services/recommend_service.h"
#include "services/route_service.h"
#include "services/search_rank_service.h"
#include "raylib.h"
#define RAYGUI_IMPLEMENTATION
#include "raygui.h"
#include <cstdio>
#include <cstring>
#include <algorithm>
#include <unordered_set>
#include <cmath>
#include <random>
#include <functional>

namespace detail_panel {

enum class ViewMode { List, Detail };
static ViewMode g_mode = ViewMode::List;
static float    g_scroll = 0.0f;
static float    g_scrollTarget = 0.0f;
static int      g_clickedId = -1;
static int      g_lastSelectedId = -1;
static bool     g_requestUndo = false;

// 布局常量（基准值在 RIGHT_BASE_W = 400px 时）
constexpr int kBasePanelPad = 14;
constexpr int kBaseCardH = 86;
constexpr int kBaseCardGap = 8;
constexpr int kBaseLineH = 28;

// 缩放辅助函数（面板宽度可拖拽调整）
static int S(int v) { return layout::Scaled(v); }
static int F(int baseSize) { return std::max(7, (int)(layout::Scaled(baseSize) * fontmgr::GetScale())); }
static int PanelPad() { return S(kBasePanelPad); }
static int CardH() { return S(kBaseCardH); }
static int CardGap() { return S(kBaseCardGap); }

// 缓存的详情照片纹理
static Texture2D g_detailPhoto = {0};
static int g_detailPhotoId = -1;

// 缓存路线规划结果，供地图叠加显示（转换为全局 RoutePoint 类型）
static services::RoutePlan g_currentRoutePlan;
static std::vector<RoutePoint> g_currentRoutePolyline;

// --- 筛选页面状态 ---
static int g_filterStep = 0;
static float g_filterBudget = 200.0f;
static int g_filterSpicy = 3;       // 0=不辣, 1=微辣, 2=中辣, 3=重辣
static int g_filterDistrict = 0;    // 商圈列表索引，0=不限
static int g_filterTag = 0;         // 标签列表索引，0=不限

// --- 排行页面状态 ---
static int g_rankMode = 0;          // 0=人气, 1=性价比
static int g_rankK = 10;

// --- 推荐页面状态 ---
static int  g_recTopK = 5;

// --- 路线页面状态 ---
static int g_routeFrom = 0;
static int g_routeTo = 1;
static int g_routeTimeLimit = 30;
static int g_routeTab = 0; // 0=搜索地点，1=收藏店面，2=智能推荐，3=一日游
static services::TravelMode g_routeTravelMode = services::TravelMode::Driving;

static char g_routeSearchText[128] = "";
static std::vector<services::SearchResultItem> g_routeSearchResults;
static std::vector<services::SearchResultItem> g_routeRecommendResults;
static unsigned int g_routeRecommendSeed = 0;

// 一日游状态
static std::vector<bool> g_tourCategorySelected;
static int g_tourTimeLimit = 120; // 默认 120 分钟
static bool g_tourUseProfile = true;
static std::vector<bool> g_tasteTagSelected;
static std::vector<std::string> g_tasteRequired;
static int g_tourMinRestaurants = 3;
static int g_tourShowMapPlan = 0; // 当前在地图上显示的方案索引

// 多方案存储
struct TourPlan {
    std::vector<int> tourIds;
    std::vector<std::string> pathNodes;
    int totalMinutes = 0;
    float score = 0.0f;
    int coveredCount = 0;
};
static std::vector<TourPlan> g_tourPlans;

// 每个方案独立的滚动偏移（避免 ScrollInput 共享 g_scroll）
static std::vector<float> s_tourScrollOffsets;

// 最近一次规划用到的参数，用于避免重复调用 API
static double s_lastUserLat = 0.0;
static double s_lastUserLng = 0.0;
static int s_lastRouteTo = -1;
static services::TravelMode s_lastTravelMode = services::TravelMode::Driving;

// 路线页面内部通用滚动偏移（搜索结果/收藏/推荐共用）
static float s_routeScroll = 0.0f;
static float s_routeScrollTarget = 0.0f;

// 覆盖层（弹窗/详情/导航）状态
enum class Overlay { None, ContextMenu, Detail, Route };
static Overlay g_overlay = Overlay::None;
static int g_overlayId = -1;
static NavPage g_overlayPrevPage = NavPage::Home;
static float g_overlayPrevScroll = 0.0f;
static Overlay g_overlayReturnTarget = Overlay::None; // 导航/详情覆盖层的返回目标


// 计算两点直线距离（千米）
static double HaversineKm(double lat1, double lng1, double lat2, double lng2) {
    const double R = 6371.0;
    double dLat = (lat2 - lat1) * PI / 180.0;
    double dLng = (lng2 - lng1) * PI / 180.0;
    double a = sin(dLat / 2.0) * sin(dLat / 2.0) +
               cos(lat1 * PI / 180.0) * cos(lat2 * PI / 180.0) *
               sin(dLng / 2.0) * sin(dLng / 2.0);
    double c = 2.0 * atan2(sqrt(a), sqrt(1.0 - a));
    return R * c;
}

// 格式化单种出行方式的耗时与距离
static void FormatRoutePreview(double distKm, services::TravelMode mode, char* buf, size_t size) {
    double distM = distKm * 1000.0;
    double speed = services::GetRoute().SpeedMetersPerMinute(mode);
    int minutes = (int)(distM / speed + 0.5);
    if (minutes < 1) minutes = 1;
    if (distKm < 1.0) {
        std::snprintf(buf, size, "%d分钟 / %.0fm", minutes, distM);
    } else {
        std::snprintf(buf, size, "%d分钟 / %.1fkm", minutes, distKm);
    }
}

// 弹出选项框（查看详情 / 导航）
static void ShowContextMenu(int restaurantId) {
    g_overlayPrevPage = chrome::CurrentPage();
    g_overlayPrevScroll = g_scroll;
    g_overlayId = restaurantId;
    g_overlay = Overlay::ContextMenu;
    g_overlayReturnTarget = Overlay::None;
}

// 直接进入导航覆盖层
static void EnterRouteOverlay(int restaurantId) {
    g_overlayPrevPage = chrome::CurrentPage();
    g_overlayPrevScroll = g_scroll;
    g_overlayId = restaurantId;
    g_overlay = Overlay::Route;
    g_overlayReturnTarget = Overlay::Detail;
    g_routeTo = restaurantId;
    s_lastRouteTo = -1;
}

// 关闭覆盖层，返回原页面
static void CloseOverlay() {
    if (g_overlay == Overlay::ContextMenu) {
        chrome::SetPage(g_overlayPrevPage);
        g_scroll = g_overlayPrevScroll;
    }
    g_overlay = Overlay::None;
    g_overlayId = -1;
    g_overlayReturnTarget = Overlay::None;
}

// 返回上一层
static void GoBackOverlay() {
    if (g_overlay == Overlay::Detail || g_overlay == Overlay::Route) {
        if (g_overlayReturnTarget == Overlay::None) {
            CloseOverlay();
        } else {
            g_overlay = g_overlayReturnTarget;
        }
    } else if (g_overlay == Overlay::ContextMenu) {
        CloseOverlay();
    }
}


void Reset() {
    g_scroll = 0.0f;
    g_scrollTarget = 0.0f;
    g_clickedId = -1;
    g_mode = ViewMode::List;
    g_lastSelectedId = -1;
    g_requestUndo = false;
}

void Init() {
    Reset();
    g_filterStep = 0;
    g_filterBudget = 200.0f;
    g_filterSpicy = 3;
    g_filterDistrict = 0;
    g_filterTag = 0;
    g_rankMode = 0;
    g_rankK = 10;
    g_recTopK = 5;
    g_routeFrom = 0;
    g_routeTo = -1;
    g_routeTimeLimit = 30;
    g_routeTab = 0;
    g_routeTravelMode = services::TravelMode::Driving;
    g_routeSearchText[0] = '\0';
    g_routeSearchResults.clear();
    g_routeRecommendResults.clear();
    g_routeRecommendSeed = 0;
    s_routeScroll = 0.0f;
    s_routeScrollTarget = 0.0f;
    s_lastRouteTo = -1;
}

static void ClampScroll(int contentH, int visibleH) {
    if (contentH <= visibleH) g_scrollTarget = 0.0f;
    else if (g_scrollTarget < 0) g_scrollTarget = 0;
    else if (g_scrollTarget > contentH - visibleH) g_scrollTarget = (float)(contentH - visibleH);
}

static void DrawScrollbar(int x, int y, int h, int contentH, int visibleH) {
    if (contentH <= visibleH) return;
    int trackH = visibleH - 4;
    float thumbH = (float)visibleH / contentH * trackH;
    float thumbY = y + 2 + (g_scroll / (contentH - visibleH)) * (trackH - thumbH);
    DrawRectangle(x, y + 2, 3, trackH, theme::Current().border_dim);
    DrawRectangle(x, (int)thumbY, 3, (int)thumbH, theme::Current().accent_dim);
}

static const Restaurant* FindRestaurant(const std::vector<Restaurant>& list, int id) {
    for (const auto& r : list) if (r.id == id) return &r;
    return nullptr;
}

static void PanelHeader(const char* title) {
    int px = layout::RightX();
    int py = layout::RightY();
    int pw = layout::RightW();
    widgets::DrawStr(title, px + PanelPad(), py + S(14), F(18), theme::Current().text_primary);
    widgets::DrawHLine(px + PanelPad(), py + S(44), pw - 2 * PanelPad(), theme::Current().divider);
}

static void BeginContent(int& contentY, int& visibleH, Rectangle& contentArea) {
    int py = layout::RightY();
    int ph = layout::RightH();
    contentY = py + S(52);
    visibleH = (py + ph) - contentY;
    contentArea = {(float)layout::RightX(), (float)contentY, (float)layout::RightW(), (float)visibleH};
    widgets::PushClip(contentArea);
}

static void EndContent(int contentY, int visibleH, int contentH) {
    widgets::PopClip();
    DrawScrollbar(layout::RightX() + layout::RightW() - 8, contentY, visibleH, contentH, visibleH);
}

static void ScrollInput(int contentY, int visibleH, int contentH) {
    Vector2 mouse = GetMousePosition();
    bool onPanel = (mouse.x >= layout::RightX() && mouse.x < layout::RightX() + layout::RightW()
                 && mouse.y >= contentY && mouse.y < contentY + visibleH);
    if (onPanel) {
        float wheel = GetMouseWheelMove();
        if (wheel != 0.0f) g_scrollTarget -= wheel * 60.0f;
    }
    ClampScroll(contentH, visibleH);
    g_scroll += (g_scrollTarget - g_scroll) * 0.25f;
}

// 商圈选择器网格（避免 ComboBox 在裁剪区域内时的层叠/裁剪问题）
static void DistrictSelector(int px, int y, int pw, const std::vector<std::string>& districts,
                             const char* label, int& selected) {
    if (label) {
        widgets::DrawStr(label, px, y, F(13), theme::Current().text_primary);
        y += 20;
    }
    int cols = 3;
    int bw = (pw - (cols - 1) * 6) / cols;
    for (size_t i = 0; i < districts.size(); i++) {
        int col = (int)i % cols;
        int row = (int)i / cols;
        Rectangle br = {(float)(px + col * (bw + 6)), (float)(y + row * 30), (float)bw, 26};
        if (widgets::ToggleButton(br, districts[i].c_str(), (int)i == selected)) selected = (int)i;
    }
}

static void QuickNavigateTo(int restaurantId, const Restaurant& r) {
    g_routeTo = restaurantId;
    chrome::SetPage(NavPage::Route);

    // 强制下次绘制时重新规划路线
    s_lastRouteTo = -1;

    char buf[128];
    std::snprintf(buf, sizeof(buf), "开始导航到 %s", r.name.c_str());
    chrome::SetStatus(buf);
}

// 返回值：0=未点击，1=点击店名
static int RestaurantCard(int px, int py, int pw, const Restaurant& r, bool isHov,
                          double /*uLat*/, double /*uLng*/, bool /*hasUserLoc*/) {
    Rectangle cardR = {(float)px, (float)py, (float)pw, (float)CardH()};
    Vector2 mouse = GetMousePosition();
    bool over = CheckCollisionPointRec(mouse, cardR);

    Color fill = over ? theme::Current().bg_card_hover : (isHov ? theme::Current().bg_card_hover : theme::Current().bg_card);
    Color border = (over || isHov) ? theme::Current().accent_dim : theme::Current().border_dim;
    widgets::DrawCard(cardR, fill, border, 0.08f);

    // 左侧图钉图标
    float pinX = cardR.x + S(16);
    float pinY = cardR.y + CardH() / 2.0f;
    widgets::DrawMapPin(pinX, pinY - S(3), S(7), theme::Current().marker,
                        theme::Current().bg_dark, theme::Current().bg_dark);

    int left = (int)cardR.x + S(34);
    int top  = (int)cardR.y + S(10);

    // 店名
    int nameFont = F(17);
    widgets::DrawStr(r.name.c_str(), left, top, nameFont, theme::Current().text_primary);
    int nameW = widgets::TextWidth(r.name.c_str(), nameFont);
    Rectangle nameR = {(float)left, (float)top, (float)nameW, (float)nameFont};
    top += nameFont + S(5);

    // 分类标签
    int catFont = F(12);
    int catW = widgets::TextWidth(r.category.c_str(), catFont) + S(12);
    int catH = catFont + S(6);
    Rectangle catR = {(float)left, (float)top, (float)catW, (float)catH};
    DrawRectangleRounded(catR, 0.3f, 4, theme::Current().accent_soft);
    widgets::DrawStrCenter(r.category.c_str(), (int)catR.x, (int)catR.y,
                          (int)catR.width, (int)catR.height, catFont, theme::Current().text_accent);

    // 评分星星（星星 + 数值）
    int starSize = F(11);
    int starY = top + (catH - starSize) / 2;
    int starX = left + catW + S(10);
    widgets::DrawStarRating(r.rating, starX, starY, starSize);

    // 价格 / 菜品行
    top += catH + S(6);
    char priceBuf[64];
    std::snprintf(priceBuf, sizeof(priceBuf), "人均 ¥%.0f · %zu 道菜", r.avgCost, r.dishes.size());
    widgets::DrawStr(priceBuf, left, top, F(12), theme::Current().text_dim);

    // 右上角 ID
    char idBuf[12];
    std::snprintf(idBuf, sizeof(idBuf), "#%d", r.id);
    widgets::DrawStrRight(idBuf, (int)cardR.x + (int)cardR.width - S(10),
                         (int)cardR.y + S(8), F(10), theme::Current().text_dim);

    if (over && IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
        if (CheckCollisionPointRec(mouse, nameR)) {
            ShowContextMenu(r.id);
            return 1;
        }
    }
    return 0;
}

// --- 首页：列表模式 ---
static void DrawHomeList(const std::vector<Restaurant>& restaurants, int hoveredId) {
    int px = layout::RightX();
    int py = layout::RightY();
    int pw = layout::RightW();

    DrawRectangle(px, py, pw, layout::RightH(), theme::Current().bg_panel);
    DrawLineEx({(float)px, (float)py}, {(float)px, (float)(py + layout::RightH())}, 1.0f, theme::Current().border);

    widgets::DrawStr("门店列表", px + PanelPad(), py + S(14), F(18), theme::Current().text_primary);
    char countBuf[32];
    std::snprintf(countBuf, sizeof(countBuf), "%zu 家门店", restaurants.size());
    widgets::DrawStrRight(countBuf, px + pw - PanelPad(), py + S(18), F(12), theme::Current().text_dim);
    widgets::DrawHLine(px + PanelPad(), py + S(44), pw - 2 * PanelPad(), theme::Current().divider);

    int contentY = py + S(52);
    int visibleH = (py + layout::RightH()) - contentY;

    if (restaurants.empty()) {
        widgets::DrawStrCenter("暂无门店数据", px, contentY, pw, visibleH, F(20), theme::Current().text_dim);
        return;
    }

    int listH = (int)restaurants.size() * (CardH() + CardGap());

    Vector2 mouse = GetMousePosition();
    bool onPanel = (mouse.x >= px && mouse.x < px + pw
                 && mouse.y >= contentY && mouse.y < contentY + visibleH);
    if (onPanel) {
        float wheel = GetMouseWheelMove();
        if (wheel != 0.0f) g_scrollTarget -= wheel * 60.0f;
    }
    ClampScroll(listH, visibleH);
    g_scroll += (g_scrollTarget - g_scroll) * 0.25f;

    Rectangle listArea = {(float)px, (float)contentY, (float)pw, (float)visibleH};
    widgets::PushClip(listArea);

    for (size_t i = 0; i < restaurants.size(); i++) {
        const Restaurant& r = restaurants[i];
        int cy = (int)(contentY + i * (CardH() + CardGap()) - g_scroll);
        if (cy + CardH() < contentY || cy > contentY + visibleH) continue;
        int clickPart = RestaurantCard(px + PanelPad(), cy, pw - 2 * PanelPad(), r, r.id == hoveredId,
                                       0.0, 0.0, false);
        if (clickPart == 1 || clickPart == 2) {
            g_clickedId = r.id;
        }
    }

    widgets::PopClip();
    DrawScrollbar(px + pw - 8, contentY, visibleH, listH, visibleH);
}

// --- 首页：详情模式 ---
static void DrawHomeDetail(const Restaurant& r, bool inOverlay = false) {
    int px = layout::RightX();
    int py = layout::RightY();
    int pw = layout::RightW();
    int ph = layout::RightH();

    DrawRectangle(px, py, pw, ph, theme::Current().bg_panel);
    DrawLineEx({(float)px, (float)py}, {(float)px, (float)(py + ph)}, 1.0f, theme::Current().border);

    Rectangle backR = {(float)(px + PanelPad()), (float)(py + S(10)), (float)S(60), (float)S(28)};
    if (widgets::Button(backR, "返回", F(13))) {
        if (inOverlay) GoBackOverlay();
        else g_clickedId = -2;
    }

    // 导航按钮：直接显示导航界面
    Rectangle navR = {(float)(px + pw - PanelPad() - S(170)), (float)(py + S(10)), (float)S(80), (float)S(28)};
    if (widgets::Button(navR, "导航", F(12))) {
        EnterRouteOverlay(r.id);
    }

    // 收藏切换按钮
    bool isFav = services::GetFavorites().Contains(r.id);
    Rectangle favR = {(float)(px + pw - PanelPad() - S(80)), (float)(py + S(10)), (float)S(80), (float)S(28)};
    if (widgets::Button(favR, isFav ? "取消收藏" : "收藏", F(12))) {
        if (isFav) services::GetFavorites().Remove(r.id);
        else services::GetFavorites().Add(r.id);
    }

    widgets::DrawStr("门店详情", px + PanelPad() + S(70), py + S(14), F(18), theme::Current().text_primary);
    widgets::DrawHLine(px + PanelPad(), py + S(48), pw - 2 * PanelPad(), theme::Current().divider);

    int contentY = py + S(58);
    int visibleH = (py + ph) - contentY;

    // 加载缓存的店面照片（如果有）
    if (g_detailPhotoId != r.id) {
        if (g_detailPhoto.id != 0) {
            UnloadTexture(g_detailPhoto);
            g_detailPhoto = {0};
        }
        if (!r.photoPath.empty() && FileExists(r.photoPath.c_str())) {
            g_detailPhoto = LoadTexture(r.photoPath.c_str());
        }
        g_detailPhotoId = r.id;
    }

    int photoH = 0;
    if (g_detailPhoto.id != 0) {
        photoH = S(240);
    }

    int detailCardH = S(162) + photoH;
    int dishesHeaderH = S(28);
    int dishH = S(58);
    int contentH = detailCardH + dishesHeaderH + (int)r.dishes.size() * dishH + S(20);
    ClampScroll(contentH, visibleH);
    g_scroll += (g_scrollTarget - g_scroll) * 0.25f;

    Rectangle contentArea = {(float)px, (float)contentY, (float)pw, (float)visibleH};
    widgets::PushClip(contentArea);

    int y = (int)(contentY - g_scroll);
    int pad = PanelPad();

    Rectangle cardR = {(float)(px + pad), (float)y,
                      (float)(pw - 2 * pad), (float)detailCardH};
    widgets::DrawCardShadow(cardR, theme::Current().bg_card, theme::Current().border, 0.06f, S(5));

    int cx = (int)cardR.x + S(14);
    int cy = (int)cardR.y + S(12);

    // 店名
    widgets::DrawStr(r.name.c_str(), cx, cy, F(20), theme::Current().text_primary);
    cy += F(20) + S(6);

    // 分类标签
    int tagFont = F(13);
    int tagW = widgets::TextWidth(r.category.c_str(), tagFont) + S(16);
    int tagH = tagFont + S(6);
    Rectangle tagR = {(float)cx, (float)cy, (float)tagW, (float)tagH};
    DrawRectangleRounded(tagR, 0.3f, 4, theme::Current().accent_soft);
    DrawRectangleRoundedLinesEx(tagR, 0.3f, 4, 1.0f, theme::Current().accent_dim);
    widgets::DrawStrCenter(r.category.c_str(), (int)tagR.x, (int)tagR.y,
                          (int)tagR.width, (int)tagR.height, tagFont, theme::Current().text_accent);

    // 评分星星
    int starSize = F(14);
    int starY = cy + (tagH - starSize) / 2;
    widgets::DrawStarRating(r.rating, cx + tagW + S(10), starY, starSize);
    cy += tagH + S(10);

    // 价格行
    char costBuf[64];
    std::snprintf(costBuf, sizeof(costBuf), "人均 ¥%.0f   最低 ¥%.0f", r.avgCost, r.minCost);
    widgets::DrawStr(costBuf, cx, cy, F(14), theme::Current().text_secondary);

    // 坐标（右对齐）
    char coordBuf[64];
    std::snprintf(coordBuf, sizeof(coordBuf), "(%.4f, %.4f)", r.lat, r.lng);
    widgets::DrawStrRight(coordBuf, (int)cardR.x + (int)cardR.width - S(14), cy, F(12), theme::Current().text_dim);
    cy += F(14) + S(8);

    // 商圈
    char districtBuf[64];
    std::snprintf(districtBuf, sizeof(districtBuf), "所属商圈：%s", r.district.c_str());
    widgets::DrawStr(districtBuf, cx, cy, F(13), theme::Current().text_secondary);

    // 店面照片
    if (g_detailPhoto.id != 0) {
        cy += F(13) + S(10);
        int imgW = pw - 2 * pad - S(28);
        int imgH = photoH - S(10);
        float scaleX = (float)imgW / g_detailPhoto.width;
        float scaleY = (float)imgH / g_detailPhoto.height;
        float scale = scaleX < scaleY ? scaleX : scaleY;
        int drawW = (int)(g_detailPhoto.width * scale);
        int drawH = (int)(g_detailPhoto.height * scale);
        int drawX = cx + (imgW - drawW) / 2;
        Rectangle src = {0, 0, (float)g_detailPhoto.width, (float)g_detailPhoto.height};
        Rectangle dst = {(float)drawX, (float)cy, (float)drawW, (float)drawH};
        DrawTexturePro(g_detailPhoto, src, dst, {0, 0}, 0.0f, WHITE);
    }

    y += detailCardH + S(14);

    widgets::DrawStr("招牌菜品", px + pad, y, F(17), theme::Current().text_primary);
    widgets::DrawHLine(px + pad, y + F(17) + S(3), pw - 2 * pad, theme::Current().divider);
    y += dishesHeaderH;

    for (size_t i = 0; i < r.dishes.size(); i++) {
        const Dish& d = r.dishes[i];
        Rectangle dR = {(float)(px + pad), (float)y,
                       (float)(pw - 2 * pad), (float)(dishH - S(4))};
        widgets::DrawCard(dR, theme::Current().bg_inset, theme::Current().border_dim, 0.1f);

        int dx = (int)dR.x + S(12);
        int dy = (int)dR.y + S(8);

        // 菜品名
        widgets::DrawStr(d.name.c_str(), dx, dy, F(15), theme::Current().text_primary);

        // 价格右对齐，与名称同行
        char buf[48];
        std::snprintf(buf, sizeof(buf), "¥%.0f", d.price);
        widgets::DrawStrRight(buf, (int)dR.x + (int)dR.width - S(12), dy, F(14), theme::Current().text_accent);
        dy += F(15) + S(8);

        // 口味标签，留有呼吸空间
        int fw = widgets::TextWidth(d.flavor.c_str(), F(11)) + S(10);
        int fh = F(11) + S(4);
        Rectangle fR = {(float)dx, (float)dy, (float)fw, (float)fh};
        DrawRectangleRounded(fR, 0.3f, 4, theme::Current().bg_card);
        widgets::DrawStrCenter(d.flavor.c_str(), (int)fR.x, (int)fR.y,
                              (int)fR.width, (int)fR.height, F(11), theme::Current().text_secondary);

        // 菜品评分右对齐，与口味同行
        char dRatingBuf[32];
        std::snprintf(dRatingBuf, sizeof(dRatingBuf), "%.1f 分", d.rating);
        widgets::DrawStrRight(dRatingBuf, (int)dR.x + (int)dR.width - S(12),
                              dy + (fh - F(12)) / 2, F(12), theme::Current().text_dim);

        y += dishH;
    }

    widgets::PopClip();
    DrawScrollbar(px + pw - 8, contentY, visibleH, contentH, visibleH);
}

// --- 设置页面 ---
static void DrawSettings() {
    int px = layout::RightX();
    int py = layout::RightY();
    int pw = layout::RightW();
    int ph = layout::RightH();
    DrawRectangle(px, py, pw, ph, theme::Current().bg_panel);
    DrawLineEx({(float)px, (float)py}, {(float)px, (float)(py + ph)}, 1.0f, theme::Current().border);

    PanelHeader("设置");

    int contentY = py + S(52);
    int y = contentY;
    int pad = PanelPad();

    // 字体大小滑动条
    widgets::DrawStr("字体大小", px + pad, y, F(14), theme::Current().text_primary);
    char fontBuf[32];
    std::snprintf(fontBuf, sizeof(fontBuf), "%.0f%%", fontmgr::GetScale() * 100.0f);
    widgets::DrawStrRight(fontBuf, px + pw - pad, y, F(14), theme::Current().text_accent);
    y += F(14) + S(8);

    Rectangle fontSliderR = {(float)(px + pad), (float)y, (float)(pw - 2 * pad), 12};
    float newScale = widgets::Slider(fontSliderR, 0.7f, 1.5f, fontmgr::GetScale());
    if (std::abs(newScale - fontmgr::GetScale()) > 0.01f) {
        fontmgr::SetScale(newScale);
    }
    y += S(40);

    // 应用信息
    widgets::DrawStrCenter("FoodExplorer v1.0", px, y, pw, 30, F(20), theme::Current().text_primary);
    y += 30;
    widgets::DrawStrCenter("舟山美食智能推荐系统", px, y, pw, 30, F(14), theme::Current().text_secondary);
    y += 30;
    widgets::DrawStrCenter("基于 C++17 + Raylib 构建", px, y, pw, 30, F(12), theme::Current().text_dim);
    y += 30;
    widgets::DrawStrCenter("点击右上角太阳/月亮图标切换主题", px, y, pw, 30, F(12), theme::Current().text_dim);
}

// --- 筛选页面 ---
static void DrawFilter(const std::vector<Restaurant>& restaurants, const MapView& map) {
    int px = layout::RightX();
    int py = layout::RightY();
    int pw = layout::RightW();

    double uLat = 0.0, uLng = 0.0;
    bool hasUserLoc = map.HasUserLocation();
    if (hasUserLoc) map.GetUserLocation(uLat, uLng);
    DrawRectangle(px, py, pw, layout::RightH(), theme::Current().bg_panel);
    DrawLineEx({(float)px, (float)py}, {(float)px, (float)(py + layout::RightH())}, 1.0f, theme::Current().border);
    PanelHeader("多条件筛选");

    auto districts = services::GetData().AllDistricts();
    auto tags = services::GetData().AllTags();
    districts.insert(districts.begin(), "不限商圈");
    tags.insert(tags.begin(), "不限分类");

    services::FilterCriteria criteria;
    criteria.maxBudget = g_filterBudget;
    criteria.maxSpiciness = static_cast<Spiciness>(g_filterSpicy);
    if (g_filterDistrict > 0 && g_filterDistrict < (int)districts.size())
        criteria.district = districts[g_filterDistrict];
    if (g_filterTag > 0 && g_filterTag < (int)tags.size())
        criteria.tag = tags[g_filterTag];

    auto allResults = services::GetFilter().Apply(restaurants, criteria);

    // 筛选条件控件固定在顶部，不参与滚动；只有下方的结果卡片可滚动
    int contentY = py + S(52);
    int y = contentY;
    const int rowH = 32;
    const int pad = PanelPad();

    // 预算滑动条
    widgets::DrawStr("人均预算上限", px + pad, y, F(20), theme::Current().text_primary);
    char buf[32]; std::snprintf(buf, sizeof(buf), "¥%.0f", g_filterBudget);
    widgets::DrawStrRight(buf, px + pw - pad, y, F(20), theme::Current().text_accent);
    y += 20;
    Rectangle sliderR = {(float)(px + pad), (float)y, (float)(pw - 2 * pad), 12};
    g_filterBudget = widgets::Slider(sliderR, 0.0f, 300.0f, g_filterBudget);
    y += rowH;

    // 辣度按钮
    widgets::DrawStr("辣度接受度", px + pad, y, F(20), theme::Current().text_primary);
    y += 22;
    const char* spicyLabels[] = {"不辣", "微辣", "中辣", "重辣"};
    int bw = (pw - 2 * pad - 18) / 4;
    for (int i = 0; i < 4; i++) {
        Rectangle br = {(float)(px + pad + i * (bw + 6)), (float)y, (float)bw, 26};
        bool sel = (g_filterSpicy == i);
        if (widgets::ToggleButton(br, spicyLabels[i], sel)) g_filterSpicy = i;
    }
    y += rowH + 4;

    // 商圈选择（简化按钮）
    widgets::DrawStr("目标商圈", px + pad, y, F(20), theme::Current().text_primary);
    y += 22;
    int dCols = 3;
    int dbw = (pw - 2 * pad - (dCols - 1) * 6) / dCols;
    for (size_t i = 0; i < districts.size(); i++) {
        int col = (int)i % dCols;
        int row = (int)i / dCols;
        Rectangle br = {(float)(px + pad + col * (dbw + 6)), (float)(y + row * 30), (float)dbw, 26};
        bool sel = ((int)i == g_filterDistrict);
        if (widgets::ToggleButton(br, districts[i].c_str(), sel)) g_filterDistrict = (int)i;
    }
    y += ((int)districts.size() + dCols - 1) / dCols * 30 + 10;

    // 标签选择
    widgets::DrawStr("分类标签", px + pad, y, F(20), theme::Current().text_primary);
    y += 22;
    int tCols = 3;
    int tbw = (pw - 2 * pad - (tCols - 1) * 6) / tCols;
    for (size_t i = 0; i < tags.size(); i++) {
        int col = (int)i % tCols;
        int row = (int)i / tCols;
        Rectangle br = {(float)(px + pad + col * (tbw + 6)), (float)(y + row * 30), (float)tbw, 26};
        bool sel = ((int)i == g_filterTag);
        if (widgets::ToggleButton(br, tags[i].c_str(), sel)) g_filterTag = (int)i;
    }
    y += ((int)tags.size() + tCols - 1) / tCols * 30 + 16;

    // 结果计数
    char countBuf[64];
    std::snprintf(countBuf, sizeof(countBuf), "共 %zu 家符合条件", allResults.size());
    widgets::DrawStr(countBuf, px + pad, y, F(20), theme::Current().text_secondary);
    y += 30;

    // 结果卡片区域：从控件底部开始，独立裁剪与滚动
    int cardsStartY = y;
    int panelBottom = py + layout::RightH();
    int visibleH = panelBottom - cardsStartY;
    int listH = (int)allResults.size() * (CardH() + CardGap());

    Rectangle cardsArea = {(float)px, (float)cardsStartY, (float)pw, (float)visibleH};
    widgets::PushClip(cardsArea);

    ScrollInput(cardsStartY, visibleH, listH);

    int cardY = cardsStartY;
    for (int id : allResults) {
        const Restaurant* r = FindRestaurant(restaurants, id);
        if (!r) continue;
        int cy = (int)(cardY - g_scroll);
        if (cy + CardH() >= cardsStartY && cy <= cardsStartY + visibleH) {
            RestaurantCard(px + pad, cy, pw - 2 * pad, *r, false,
                           uLat, uLng, hasUserLoc);
        }
        cardY += CardH() + CardGap();
    }

    widgets::PopClip();
    DrawScrollbar(px + pw - 8, cardsStartY, visibleH, listH, visibleH);
}

// --- 收藏页面 ---
static void DrawFavorites(const std::vector<Restaurant>& restaurants, const MapView& map) {
    int px = layout::RightX();
    int py = layout::RightY();
    int pw = layout::RightW();
    DrawRectangle(px, py, pw, layout::RightH(), theme::Current().bg_panel);

    double uLat = 0.0, uLng = 0.0;
    bool hasUserLoc = map.HasUserLocation();
    if (hasUserLoc) map.GetUserLocation(uLat, uLng);
    DrawLineEx({(float)px, (float)py}, {(float)px, (float)(py + layout::RightH())}, 1.0f, theme::Current().border);
    PanelHeader("我的收藏");

    auto ids = services::GetFavorites().List();

    int contentY, visibleH;
    Rectangle contentArea;
    BeginContent(contentY, visibleH, contentArea);

    int y = contentY;

    // 清空按钮
    Rectangle clearR = {(float)(px + PanelPad()), (float)y, 80, 28};
    if (widgets::Button(clearR, "清空", F(12))) services::GetFavorites().Clear();
    y += 40;

    if (ids.empty()) {
        widgets::DrawStrCenter("暂无收藏门店", px, y, pw, visibleH - 40, F(15), theme::Current().text_dim);
        EndContent(contentY, visibleH, visibleH);
        return;
    }

    int listH = (int)ids.size() * (CardH() + CardGap() + 26) + (y - contentY);
    ScrollInput(contentY, visibleH, listH);

    for (int id : ids) {
        const Restaurant* r = FindRestaurant(restaurants, id);
        if (!r) continue;
        int cy = (int)(y - g_scroll);
        if (cy + CardH() >= contentY && cy <= contentY + visibleH) {
            RestaurantCard(px + PanelPad(), cy, pw - 2 * PanelPad(), *r, false,
                           uLat, uLng, hasUserLoc);
            Rectangle removeR = {(float)(px + pw - PanelPad() - 60), (float)(cy + CardH() + 4), 60, 22};
            if (widgets::Button(removeR, "移除", F(11))) services::GetFavorites().Remove(id);
        }
        y += CardH() + CardGap() + 26;
    }

    EndContent(contentY, visibleH, listH);
}

// --- 排行页面 ---
static void DrawRanking(const std::vector<Restaurant>& restaurants, const MapView& map) {
    int px = layout::RightX();
    int py = layout::RightY();
    int pw = layout::RightW();
    DrawRectangle(px, py, pw, layout::RightH(), theme::Current().bg_panel);

    double uLat = 0.0, uLng = 0.0;
    bool hasUserLoc = map.HasUserLocation();
    if (hasUserLoc) map.GetUserLocation(uLat, uLng);
    DrawLineEx({(float)px, (float)py}, {(float)px, (float)(py + layout::RightH())}, 1.0f, theme::Current().border);
    PanelHeader("人气排行");

    int contentY, visibleH;
    Rectangle contentArea;
    BeginContent(contentY, visibleH, contentArea);

    int y = contentY;

    // 模式切换
    const char* modeLabels[] = {"按评分", "按性价比"};
    int bw = (pw - 2 * PanelPad() - 6) / 2;
    for (int i = 0; i < 2; i++) {
        Rectangle br = {(float)(px + PanelPad() + i * (bw + 6)), (float)y, (float)bw, 28};
        bool sel = (g_rankMode == i);
        if (widgets::ToggleButton(br, modeLabels[i], sel)) g_rankMode = i;
    }
    y += 40;

    // K 值滑动条
    widgets::DrawStr("榜单长度", px + PanelPad(), y, F(14), theme::Current().text_primary);
    char kBuf[16]; std::snprintf(kBuf, sizeof(kBuf), "%d", g_rankK);
    widgets::DrawStrRight(kBuf, px + pw - PanelPad(), y, F(14), theme::Current().text_accent);
    y += 20;
    Rectangle sliderR = {(float)(px + PanelPad()), (float)y, (float)(pw - 2 * PanelPad()), 12};
    g_rankK = (int)widgets::Slider(sliderR, 1.0f, 25.0f, (float)g_rankK);
    y += 36;

    auto mode = (g_rankMode == 0) ? services::RankingMode::Popularity : services::RankingMode::CostPerformance;
    auto ranked = services::GetRanking().TopK(restaurants, mode, g_rankK);

    int listH = (int)ranked.size() * 54 + (y - contentY);
    ScrollInput(contentY, visibleH, listH);

    int rank = 1;
    for (const auto& item : ranked) {
        const Restaurant* r = FindRestaurant(restaurants, item.id);
        if (!r) continue;
        int cy = (int)(y - g_scroll);
        if (cy + 50 >= contentY && cy <= contentY + visibleH) {
            Rectangle rowR = {(float)(px + PanelPad()), (float)cy, (float)(pw - 2 * PanelPad()), 48};
            Color fill = (rank <= 3) ? theme::Current().accent_soft : theme::Current().bg_card;
            widgets::DrawCard(rowR, fill, theme::Current().border_dim, 0.05f);

            char rankBuf[8]; std::snprintf(rankBuf, sizeof(rankBuf), "#%d", rank);
            widgets::DrawStr(rankBuf, (int)rowR.x + 10, (int)rowR.y + 14, F(20),
                             (rank <= 3) ? theme::Current().text_accent : theme::Current().text_dim);
            int nameFont = F(15);
            widgets::DrawStr(r->name.c_str(), (int)rowR.x + 45, (int)rowR.y + 8, nameFont, theme::Current().text_primary);
            widgets::DrawStr(item.label.c_str(), (int)rowR.x + 45, (int)rowR.y + 28, F(12), theme::Current().text_secondary);

            Rectangle nameR = {(float)(rowR.x + 45), rowR.y + 8,
                               (float)widgets::TextWidth(r->name.c_str(), nameFont), (float)nameFont};

            if (CheckCollisionPointRec(GetMousePosition(), nameR) && IsMouseButtonReleased(MOUSE_BUTTON_LEFT))
                ShowContextMenu(item.id);
        }
        y += 54;
        rank++;
    }

    EndContent(contentY, visibleH, listH);
}

// --- 推荐页面 ---
static void DrawRecommend(const std::vector<Restaurant>& restaurants, const MapView& map) {
    int px = layout::RightX();
    int py = layout::RightY();
    int pw = layout::RightW();
    DrawRectangle(px, py, pw, layout::RightH(), theme::Current().bg_panel);

    double uLat = 0.0, uLng = 0.0;
    bool hasUserLoc = map.HasUserLocation();
    if (hasUserLoc) map.GetUserLocation(uLat, uLng);
    DrawLineEx({(float)px, (float)py}, {(float)px, (float)(py + layout::RightH())}, 1.0f, theme::Current().border);
    PanelHeader("智能推荐");

    int contentY, visibleH;
    Rectangle contentArea;
    BeginContent(contentY, visibleH, contentArea);

    int y = contentY;
    widgets::DrawStr("你的口味画像", px + PanelPad(), y, F(14), theme::Current().text_primary);
    y += F(14) + S(8);

    auto userFavs = services::GetFavorites().List();
    services::UserProfile profile = services::GetRecommend().BuildProfileFromFavorites(restaurants, userFavs);

    // 显示推导标签（只读）
    struct TagInfo { const char* label; float value; };
    TagInfo tags[] = {
        {"喜辣", profile.spicy},
        {"喜甜", profile.sweet},
        {"价格敏感", profile.priceSensitive},
        {"喜海鲜", profile.seafood},
    };
    int tx = px + PanelPad();
    int tagCount = 0;
    for (const auto& t : tags) {
        if (t.value < 0.35f) continue; // 只显示显著偏好
        int tw = widgets::TextWidth(t.label, F(12)) + S(14);
        int th = F(12) + S(6);
        Rectangle tr = {(float)tx, (float)y, (float)tw, (float)th};
        DrawRectangleRounded(tr, 0.3f, 4, theme::Current().accent_soft);
        DrawRectangleRoundedLinesEx(tr, 0.3f, 4, 1.0f, theme::Current().accent_dim);
        widgets::DrawStrCenter(t.label, (int)tr.x, (int)tr.y,
                              (int)tr.width, (int)tr.height, F(12), theme::Current().text_accent);
        tx += tw + S(6);
        tagCount++;
    }
    if (tagCount == 0) {
        widgets::DrawStr("暂无显著偏好（收藏门店后自动生成）", px + PanelPad(), y + S(3), F(12), theme::Current().text_dim);
    }
    y += F(12) + S(10);

    auto contentRecs = services::GetRecommend().ContentRecommend(restaurants, profile, g_recTopK);

    widgets::DrawStr("内容推荐 (余弦相似度)", px + PanelPad(), y, F(14), theme::Current().text_primary);
    y += 26;

    if (userFavs.empty()) {
        widgets::DrawStr("您的口味偏好信息不足，快去收藏你喜欢的餐厅吧！", px + PanelPad(), y, F(12), theme::Current().text_dim);
        y += 30;
    }

    for (const auto& item : contentRecs) {
        const Restaurant* r = FindRestaurant(restaurants, item.id);
        if (!r) continue;
        int cy = (int)(y - g_scroll);
        if (cy + 50 >= contentY && cy <= contentY + visibleH) {
            Rectangle rowR = {(float)(px + PanelPad()), (float)cy, (float)(pw - 2 * PanelPad()), 48};
            widgets::DrawCard(rowR, theme::Current().bg_card, theme::Current().border_dim, 0.05f);
            int nameFont = F(15);
            widgets::DrawStr(r->name.c_str(), (int)rowR.x + 12, (int)rowR.y + 8, nameFont, theme::Current().text_primary);
            widgets::DrawStr(item.reason.c_str(), (int)rowR.x + 12, (int)rowR.y + 28, F(12), theme::Current().text_secondary);
            Rectangle nameR = {(float)(rowR.x + 12), rowR.y + 8,
                               (float)widgets::TextWidth(r->name.c_str(), nameFont), (float)nameFont};

            if (CheckCollisionPointRec(GetMousePosition(), nameR) && IsMouseButtonReleased(MOUSE_BUTTON_LEFT))
                ShowContextMenu(item.id);
        }
        y += 54;
    }

    y += S(16);
    widgets::DrawStr("达人协同过滤", px + PanelPad(), y, F(14), theme::Current().text_primary);
    y += F(14) + S(8);

    auto collabRecs = services::GetRecommend().CollaborativeRecommend(restaurants, userFavs, g_recTopK);

    if (collabRecs.empty()) {
        widgets::DrawStr("收藏门店后可生成协同过滤推荐", px + PanelPad(), y, F(12), theme::Current().text_dim);
        y += 30;
    }
    for (const auto& item : collabRecs) {
        const Restaurant* r = FindRestaurant(restaurants, item.id);
        if (!r) continue;
        int cy = (int)(y - g_scroll);
        if (cy + 50 >= contentY && cy <= contentY + visibleH) {
            Rectangle rowR = {(float)(px + PanelPad()), (float)cy, (float)(pw - 2 * PanelPad()), 48};
            widgets::DrawCard(rowR, theme::Current().bg_card, theme::Current().border_dim, 0.05f);
            int nameFont = F(15);
            widgets::DrawStr(r->name.c_str(), (int)rowR.x + 12, (int)rowR.y + 8, nameFont, theme::Current().text_primary);
            widgets::DrawStr(item.reason.c_str(), (int)rowR.x + 12, (int)rowR.y + 28, F(12), theme::Current().text_secondary);
            Rectangle nameR = {(float)(rowR.x + 12), rowR.y + 8,
                               (float)widgets::TextWidth(r->name.c_str(), nameFont), (float)nameFont};

            if (CheckCollisionPointRec(GetMousePosition(), nameR) && IsMouseButtonReleased(MOUSE_BUTTON_LEFT))
                ShowContextMenu(item.id);
        }
        y += 54;
    }

    int contentH = y - contentY;
    ScrollInput(contentY, visibleH, contentH);
    EndContent(contentY, visibleH, contentH);
}

// --- 路线页面辅助函数 ---

static void UpdateRoutePlan(double uLat, double uLng, const Restaurant& dest) {
    if (std::abs(uLat - s_lastUserLat) > 1e-6 ||
        std::abs(uLng - s_lastUserLng) > 1e-6 ||
        dest.id != s_lastRouteTo ||
        g_routeTravelMode != s_lastTravelMode) {
        g_currentRoutePlan = services::GetRoute().ShortestRouteFromUser(uLat, uLng, dest, g_routeTravelMode);
        g_currentRoutePolyline.clear();
        for (const auto& p : g_currentRoutePlan.polyline) {
            g_currentRoutePolyline.push_back({p.lat, p.lng});
        }
        s_lastUserLat = uLat;
        s_lastUserLng = uLng;
        s_lastRouteTo = dest.id;
        s_lastTravelMode = g_routeTravelMode;
    }
}

static int DrawRouteSummary(int px, int y, int pw) {
    if (!g_currentRoutePlan.reachable) {
        widgets::DrawStr("无法规划路线", px + PanelPad(), y, F(13), theme::Current().text_dim);
        return y + 30;
    }
    char buf[80];
    const char* modeName = (g_routeTravelMode == services::TravelMode::Walking) ? "步行" : "驾车";
    std::snprintf(buf, sizeof(buf), "[%s] 预计耗时 %d 分钟  约 %.1f 公里",
                  modeName, g_currentRoutePlan.minutes, g_currentRoutePlan.distance / 1000.0);
    widgets::DrawStr(buf, px + PanelPad(), y, F(14), theme::Current().text_accent);
    y += 24;

    widgets::DrawStr("路线节点", px + PanelPad(), y, F(14), theme::Current().text_primary);
    y += 22;
    std::string pathStr;
    for (size_t i = 0; i < g_currentRoutePlan.pathNodes.size(); i++) {
        if (i) pathStr += " -> ";
        pathStr += g_currentRoutePlan.pathNodes[i];
    }
    widgets::WrapText(pathStr.c_str(), px + PanelPad(), y, pw - 2 * PanelPad(),
                      F(12), theme::Current().text_secondary);
    return y + 40;
}

static int DrawRouteResultRow(int px, int y, int pw, const Restaurant& r, bool selected,
                              const char* extra) {
    Rectangle rowR = {(float)(px + PanelPad()), (float)y, (float)(pw - 2 * PanelPad()), 36};
    Vector2 mouse = GetMousePosition();
    bool hov = CheckCollisionPointRec(mouse, rowR);
    Color fill = selected ? theme::Current().accent_soft
                : hov     ? theme::Current().bg_card_hover
                          : theme::Current().bg_card;
    widgets::DrawCard(rowR, fill, selected ? theme::Current().accent : theme::Current().border_dim, 0.08f);

    widgets::DrawStr(r.name.c_str(), (int)rowR.x + 10, (int)rowR.y + 6, F(13),
                     selected ? theme::Current().text_accent : theme::Current().text_primary);
    if (extra && extra[0]) {
        widgets::DrawStrRight(extra, (int)rowR.x + (int)rowR.width - 10, (int)rowR.y + 6,
                              F(11), theme::Current().text_dim);
    }

    if (hov && IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
        g_routeTo = r.id;
    }
    return y + 40;
}

static void ClampRouteScroll(int contentH, int visibleH) {
    if (contentH <= visibleH) {
        s_routeScrollTarget = 0.0f;
    } else {
        if (s_routeScrollTarget < 0) s_routeScrollTarget = 0;
        if (s_routeScrollTarget > contentH - visibleH) s_routeScrollTarget = (float)(contentH - visibleH);
    }
    s_routeScroll += (s_routeScrollTarget - s_routeScroll) * 0.25f;
}

static void DrawRouteResultList(int px, int listY, int pw, int listH,
                                const std::vector<services::SearchResultItem>& items,
                                const std::vector<Restaurant>& restaurants) {
    Rectangle listR = {(float)(px + PanelPad()), (float)listY,
                       (float)(pw - 2 * PanelPad()), (float)listH};
    widgets::DrawCard(listR, theme::Current().bg_inset, theme::Current().border_dim, 0.06f);

    Vector2 mouse = GetMousePosition();
    bool onList = (mouse.x >= listR.x && mouse.x < listR.x + listR.width &&
                   mouse.y >= listR.y && mouse.y < listR.y + listR.height);
    if (onList) {
        float wheel = GetMouseWheelMove();
        if (wheel != 0.0f) s_routeScrollTarget -= wheel * 40.0f;
    }

    int contentH = (int)items.size() * 40;
    ClampRouteScroll(contentH, listH);

    widgets::PushClip(listR);
    for (size_t i = 0; i < items.size(); i++) {
        int ry = (int)(listR.y + i * 40 - s_routeScroll);
        if (ry + 40 < listR.y || ry > listR.y + listH) continue;
        const Restaurant* r = FindRestaurant(restaurants, items[i].id);
        if (!r) continue;
        bool selected = (g_routeTo == r->id);
        DrawRouteResultRow(px, ry, pw, *r, selected, items[i].reason.c_str());
    }
    widgets::PopClip();

    // 滚动条
    if (contentH > listH) {
        int trackH = listH - 4;
        float thumbH = (float)listH / contentH * trackH;
        float thumbY = listR.y + 2 + (s_routeScroll / (contentH - listH)) * (trackH - thumbH);
        DrawRectangle((int)(listR.x + listR.width - 4), (int)(listR.y + 2), 3, trackH, theme::Current().border_dim);
        DrawRectangle((int)(listR.x + listR.width - 4), (int)thumbY, 3, (int)thumbH, theme::Current().accent_dim);
    }
}

static void DrawRouteSearch(const std::vector<Restaurant>& restaurants, int px, int y,
                            int pw, int areaH, double uLat, double uLng, bool hasUserLoc) {
    int pad = PanelPad();

    // 搜索输入框（使用 raygui 的 GuiTextBox 支持完整文本输入）
    static bool searchEditMode = false;
    Rectangle inputR = {(float)(px + pad), (float)y, (float)(pw - 2 * pad - 70), 28};

    // 手动焦点管理：点击输入框内进入编辑，点击外部退出编辑
    Vector2 mouse = GetMousePosition();
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        bool mouseInInput = CheckCollisionPointRec(mouse, inputR);
        if (mouseInInput) searchEditMode = true;
        else searchEditMode = false;
    }

    // 设置 raygui 使用我们的中文字体
    GuiSetFont(fontmgr::Get());

    // 搜索框选中（按下）状态边框颜色：深色模式白色，浅色模式浅黄色
    Color searchFocusColor = theme::IsDark() ? WHITE : (Color){255, 245, 200, 255};
    GuiSetStyle(TEXTBOX, BORDER_COLOR_PRESSED, ColorToInt(searchFocusColor));

    // GuiTextBox 处理文本输入，返回 1 表示鼠标点击或 Enter 导致状态变化
    int result = GuiTextBox(inputR, g_routeSearchText, sizeof(g_routeSearchText), searchEditMode);
    if (result == 1) searchEditMode = !searchEditMode;

    // 搜索按钮
    Rectangle searchBtnR = {(float)(px + pw - pad - 60), (float)y, 60, 28};
    bool clickedSearch = widgets::Button(searchBtnR, "搜索", F(12));

    // Enter 键作为搜索快捷键（在中文输入法确认后也能触发）
    bool enterSearch = (IsKeyPressed(KEY_ENTER) && !searchEditMode);

    if (clickedSearch || enterSearch) {
        if (hasUserLoc) {
            g_routeSearchResults = services::GetSearchRank().Search(restaurants, g_routeSearchText, uLat, uLng, 20);
        } else {
            g_routeSearchResults = services::GetSearchRank().Search(restaurants, g_routeSearchText, 0.0, 0.0, 20);
        }
        s_routeScroll = 0.0f;
        s_routeScrollTarget = 0.0f;
        searchEditMode = false; // 搜索后退出编辑模式
    }
    y += 38;

    // 结果列表
    int listH = areaH - 38 - 75;
    if (listH < 40) listH = 40;
    DrawRouteResultList(px, y, pw, listH, g_routeSearchResults, restaurants);

    // 路线摘要
    if (g_routeTo >= 0 && hasUserLoc) {
        const Restaurant* dest = FindRestaurant(restaurants, g_routeTo);
        if (dest) UpdateRoutePlan(uLat, uLng, *dest);
        DrawRouteSummary(px, y + listH + 10, pw);
    } else {
        widgets::DrawStr("点击列表中的门店开始导航", px + pad, y + listH + 10, F(13), theme::Current().text_dim);
    }
}

static void RefreshRecommendations(const std::vector<Restaurant>& restaurants,
                                   double uLat, double uLng, bool hasUserLoc) {
    auto favIds = services::GetFavorites().List();
    if (favIds.empty()) {
        g_routeRecommendResults.clear();
        return;
    }

    // 基于收藏构建画像，再用内容推荐生成候选
    auto profile = services::GetRecommend().BuildProfileFromFavorites(restaurants, favIds);
    auto candidates = services::GetRecommend().ContentRecommend(restaurants, profile, 50);

    // 排除已收藏的餐厅
    std::unordered_set<int> favSet(favIds.begin(), favIds.end());
    std::vector<const Restaurant*> pool;
    pool.reserve(candidates.size());
    for (const auto& item : candidates) {
        if (favSet.count(item.id)) continue;
        const Restaurant* r = FindRestaurant(restaurants, item.id);
        if (r) pool.push_back(r);
    }

    // 加入随机性：用种子打乱前 N 个，再用加权排序取前 5
    if (g_routeRecommendSeed == 0) g_routeRecommendSeed = (unsigned int)GetTime();
    std::mt19937 rng(g_routeRecommendSeed);
    std::shuffle(pool.begin(), pool.end(), rng);
    if (pool.size() > 20) pool.resize(20);

    if (hasUserLoc) {
        g_routeRecommendResults = services::GetSearchRank().Rank(pool, uLat, uLng, 5);
    } else {
        g_routeRecommendResults = services::GetSearchRank().Rank(pool, 0.0, 0.0, 5);
    }
}

static void DrawRouteRecommend(const std::vector<Restaurant>& restaurants, int px, int y,
                               int pw, int areaH, double uLat, double uLng, bool hasUserLoc) {
    int pad = PanelPad();

    // 刷新按钮
    Rectangle refreshR = {(float)(px + pw - pad - 80), (float)y, 80, 28};
    if (widgets::Button(refreshR, "刷新推荐", F(12))) {
        g_routeRecommendSeed++;
        RefreshRecommendations(restaurants, uLat, uLng, hasUserLoc);
        s_routeScroll = 0.0f;
        s_routeScrollTarget = 0.0f;
    }
    widgets::DrawStr("根据您的收藏推荐", px + pad, y + 6, F(13), theme::Current().text_primary);
    y += 38;

    // 首次进入或收藏变化时自动生成
    bool hasFavorites = !services::GetFavorites().List().empty();
    if (g_routeRecommendResults.empty() && hasFavorites) {
        RefreshRecommendations(restaurants, uLat, uLng, hasUserLoc);
    }

    if (!hasFavorites) {
        widgets::DrawStr("暂无收藏，无法推荐。请先收藏门店。", px + pad, y, F(13), theme::Current().text_dim);
        return;
    }
    if (g_routeRecommendResults.empty()) {
        widgets::DrawStr("暂无推荐结果，请点击刷新重试。", px + pad, y, F(13), theme::Current().text_dim);
        return;
    }

    int listH = areaH - 38 - 75;
    if (listH < 40) listH = 40;
    DrawRouteResultList(px, y, pw, listH, g_routeRecommendResults, restaurants);

    if (g_routeTo >= 0 && hasUserLoc) {
        const Restaurant* dest = FindRestaurant(restaurants, g_routeTo);
        if (dest) UpdateRoutePlan(uLat, uLng, *dest);
        DrawRouteSummary(px, y + listH + 10, pw);
    } else {
        widgets::DrawStr("点击列表中的门店开始导航", px + pad, y + listH + 10, F(13), theme::Current().text_dim);
    }
}

static void DrawRouteFavorites(const std::vector<Restaurant>& restaurants, int px, int y,
                               int pw, int areaH, double uLat, double uLng, bool hasUserLoc) {
    int pad = PanelPad();
    auto favIds = services::GetFavorites().List();

    if (favIds.empty()) {
        widgets::DrawStr("暂无收藏门店，请在地图或列表中点击心形图标收藏", px + pad, y, F(13), theme::Current().text_dim);
        return;
    }

    // 将收藏转换为 SearchResultItem，按综合加权分排序
    std::vector<const Restaurant*> favPtrs;
    favPtrs.reserve(favIds.size());
    for (int id : favIds) {
        const Restaurant* r = FindRestaurant(restaurants, id);
        if (r) favPtrs.push_back(r);
    }
    std::vector<services::SearchResultItem> favRanked;
    if (hasUserLoc) {
        favRanked = services::GetSearchRank().Rank(favPtrs, uLat, uLng, (int)favPtrs.size());
    } else {
        favRanked = services::GetSearchRank().Rank(favPtrs, 0.0, 0.0, (int)favPtrs.size());
    }

    int listH = areaH - 75;
    if (listH < 40) listH = 40;
    DrawRouteResultList(px, y, pw, listH, favRanked, restaurants);

    if (g_routeTo >= 0 && hasUserLoc) {
        const Restaurant* dest = FindRestaurant(restaurants, g_routeTo);
        if (dest) UpdateRoutePlan(uLat, uLng, *dest);
        DrawRouteSummary(px, y + listH + 10, pw);
    } else {
        widgets::DrawStr("点击列表中的门店开始导航", px + pad, y + listH + 10, F(13), theme::Current().text_dim);
    }
}

// --- 一日游计划 ---

// 口味标签
static const std::vector<std::string> kTasteTags = {"喜辣", "喜甜", "喜海鲜", "清淡养生", "高性价比"};

// 计算餐厅与用户口味画像的匹配得分 (0~1)
static float TasteScore(const Restaurant& r, const services::UserProfile& prof) {
    float s = 0.0f;
    // 喜辣匹配
    int spicy = (int)GetSpiciness(r);
    float spicyVal = spicy > 0 ? spicy * 0.25f : 0.2f;
    s += prof.spicy * spicyVal;
    // 喜甜匹配
    float sweet = (r.category.find("甜") != std::string::npos || r.category.find("点") != std::string::npos) ? 0.7f : 0.1f;
    s += prof.sweet * sweet;
    // 海鲜匹配
    float seafood = (r.category.find("海鲜") != std::string::npos) ? 1.0f : 0.1f;
    s += prof.seafood * seafood;
    // 性价比匹配
    float affordability = r.avgCost < 50 ? 1.0f : (r.avgCost < 120 ? 0.5f : 0.1f);
    s += prof.priceSensitive * affordability;
    return s / 4.0f; // 归一化到 0~1
}

// 根据口味标签匹配餐厅
static float TagMatchScore(const Restaurant& r, const std::vector<std::string>& tags) {
    if (tags.empty()) return 0.5f;
    float s = 0.0f;
    int spicy = (int)GetSpiciness(r);
    for (const auto& t : tags) {
        if (t == "喜辣" && spicy > 0) s += 0.3f;
        if (t == "喜甜" && (r.category.find("甜") != std::string::npos || r.category.find("点") != std::string::npos)) s += 0.3f;
        if (t == "喜海鲜" && r.category.find("海鲜") != std::string::npos) s += 0.3f;
        if (t == "清淡养生" && (r.category.find("素") != std::string::npos || spicy == 0)) s += 0.3f;
        if (t == "高性价比" && r.avgCost < 60) s += 0.3f;
    }
    return std::min(s / (float)tags.size(), 1.0f);
}

// 贪心最近邻路线核心
// hasOther: true 表示允许不限种类填充额外店铺
static TourPlan GreedyTour(const std::vector<Restaurant>& restaurants,
                           const std::vector<std::string>& requiredCategories,
                           bool hasOther, int minRestaurants,
                           double startLat, double startLng, int timeLimit,
                           std::function<double(const Restaurant&)> scoreFn) {
    TourPlan plan;
    std::unordered_set<std::string> covered;
    double curLat = startLat, curLng = startLng;
    plan.pathNodes.push_back("我的位置");

    // 第一阶段：覆盖必选类别
    while (covered.size() < requiredCategories.size() && plan.totalMinutes < timeLimit) {
        const Restaurant* best = nullptr;
        double bestScore = -1e18;
        int bestMinutes = 0;

        for (const auto& r : restaurants) {
            bool coversNew = false;
            for (const auto& req : requiredCategories) {
                if (r.category == req && !covered.count(req)) { coversNew = true; break; }
            }
            if (!coversNew) continue;
            if (std::find(plan.tourIds.begin(), plan.tourIds.end(), r.id) != plan.tourIds.end()) continue;

            double dlat = r.lat - curLat;
            double dlng = r.lng - curLng;
            double dist = std::sqrt(dlat * dlat + dlng * dlng) * 111000.0;
            double speed = services::RouteService::SpeedMetersPerMinute(g_routeTravelMode);
            int minutes = (int)(dist / speed);

            double extraScore = scoreFn(r);
            // 综合评分：优先距离近 + 口味匹配
            double combScore = -dist * 0.6 + extraScore * 50000.0;

            if (combScore > bestScore) {
                bestScore = combScore;
                best = &r;
                bestMinutes = minutes;
            }
        }

        if (!best) break;

        for (const auto& req : requiredCategories) {
            if (best->category == req) covered.insert(req);
        }
        plan.tourIds.push_back(best->id);
        plan.pathNodes.push_back(best->name);
        curLat = best->lat;
        curLng = best->lng;
        plan.totalMinutes += bestMinutes;
    }

    // 第二阶段：不限种类填充（补偿到 minRestaurants）
    if (hasOther && (int)plan.tourIds.size() < minRestaurants) {
        int needed = minRestaurants - (int)plan.tourIds.size();
        while (needed > 0 && plan.totalMinutes < timeLimit) {
            const Restaurant* best = nullptr;
            double bestScore = -1e18;
            int bestMinutes = 0;

            for (const auto& r : restaurants) {
                if (std::find(plan.tourIds.begin(), plan.tourIds.end(), r.id) != plan.tourIds.end()) continue;

                double dlat = r.lat - curLat;
                double dlng = r.lng - curLng;
                double dist = std::sqrt(dlat * dlat + dlng * dlng) * 111000.0;
                double speed = services::RouteService::SpeedMetersPerMinute(g_routeTravelMode);
                int minutes = (int)(dist / speed);

                double extraScore = scoreFn(r);
                double combScore = -dist * 0.3 + extraScore * 60000.0;

                if (combScore > bestScore) {
                    bestScore = combScore;
                    best = &r;
                    bestMinutes = minutes;
                }
            }

            if (!best) break;

            plan.tourIds.push_back(best->id);
            plan.pathNodes.push_back(best->name);
            curLat = best->lat;
            curLng = best->lng;
            plan.totalMinutes += bestMinutes;
            needed--;
        }
    }

    plan.coveredCount = (int)covered.size();
    return plan;
}

static void UpdateTourMapPolyline(double uLat, double uLng,
                                   const std::vector<Restaurant>& restaurants,
                                   int planIndex);

static void DrawRouteOneDayTour(const std::vector<Restaurant>& restaurants, int px, int y,
                                int pw, int areaH, double uLat, double uLng, bool hasUserLoc) {
    int pad = PanelPad();
    auto allTags = services::GetData().AllTags();
    
    // 初始化状态
    if (g_tourCategorySelected.size() != allTags.size()) {
        g_tourCategorySelected.assign(allTags.size(), false);
    }
    if (g_tasteTagSelected.size() != kTasteTags.size()) {
        g_tasteTagSelected.assign(kTasteTags.size(), false);
    }

    // === 智能推荐开关 ===
    Rectangle profileR = {(float)(px + pad), (float)y, (float)(pw - 2 * pad), 24};
    if (widgets::ToggleButton(profileR, "根据口味画像智能推荐", g_tourUseProfile, F(12))) {
        g_tourUseProfile = !g_tourUseProfile;
    }
    y += 28;

    // === 时间限制滑动条 (15~500 分钟) ===
    widgets::DrawStr("计划时长（分钟）", px + pad, y, F(13), theme::Current().text_primary);
    char timeBuf[16];
    std::snprintf(timeBuf, sizeof(timeBuf), "%d", g_tourTimeLimit);
    widgets::DrawStrRight(timeBuf, px + pw - pad, y, F(13), theme::Current().text_accent);
    y += 20;
    
    Rectangle timeSliderR = {(float)(px + pad), (float)y, (float)(pw - 2 * pad), 12};
    g_tourTimeLimit = (int)widgets::Slider(timeSliderR, 15.0f, 500.0f, (float)g_tourTimeLimit);
    y += 28;

    // === 口味标签选择 ===
    widgets::DrawStr("口味偏好（可多选）", px + pad, y, F(13), theme::Current().text_primary);
    y += 22;

    int tasteCols = 3;
    int tasteBw = (pw - 2 * pad - (tasteCols - 1) * 6) / tasteCols;
    for (size_t i = 0; i < kTasteTags.size(); i++) {
        int col = (int)i % tasteCols;
        int row = (int)i / tasteCols;
        Rectangle br = {(float)(px + pad + col * (tasteBw + 6)), (float)(y + row * 28), (float)tasteBw, 24};
        if (widgets::ToggleButton(br, kTasteTags[i].c_str(), g_tasteTagSelected[i])) {
            g_tasteTagSelected[i] = !g_tasteTagSelected[i];
        }
    }
    y += ((int)kTasteTags.size() + tasteCols - 1) / tasteCols * 28 + 10;

    // === 类别选择 ===
    widgets::DrawStr("必吃类别", px + pad, y, F(13), theme::Current().text_primary);
    y += 22;
    
    int tagCols = 3;
    int tagBw = (pw - 2 * pad - (tagCols - 1) * 6) / tagCols;
    for (size_t i = 0; i < allTags.size(); i++) {
        int col = (int)i % tagCols;
        int row = (int)i / tagCols;
        Rectangle br = {(float)(px + pad + col * (tagBw + 6)), (float)(y + row * 28), (float)tagBw, 24};
        if (widgets::ToggleButton(br, allTags[i].c_str(), g_tourCategorySelected[i])) {
            g_tourCategorySelected[i] = !g_tourCategorySelected[i];
        }
    }
    y += ((int)allTags.size() + tagCols - 1) / tagCols * 28 + 8;

    // === 不限种类 + 最少餐厅数 ===
    Rectangle otherR = {(float)(px + pad), (float)y, (float)(pw * 0.45f), 24};
    static bool g_tourHasOther = true;
    if (widgets::ToggleButton(otherR, "不限种类", g_tourHasOther, F(12))) {
        g_tourHasOther = !g_tourHasOther;
    }

    widgets::DrawStr("至少", px + pad + (int)(pw * 0.45f) + 10, y + 4, F(12), theme::Current().text_primary);
    char minRstr[8];
    std::snprintf(minRstr, sizeof(minRstr), "%d 家", g_tourMinRestaurants);
    Rectangle minRSlider = {(float)(px + pad + (int)(pw * 0.45f) + 40), (float)y, (float)(pw - 2 * pad - (int)(pw * 0.45f) - 40), 20};
    g_tourMinRestaurants = (int)widgets::Slider(minRSlider, 1.0f, 20.0f, (float)g_tourMinRestaurants);
    widgets::DrawStrRight(minRstr, px + pw - pad, y + 4, F(12), theme::Current().text_accent);
    y += 28;

    // === 收集选中类别和口味 ===
    std::vector<std::string> requiredCategories;
    for (size_t i = 0; i < allTags.size(); i++) {
        if (g_tourCategorySelected[i]) requiredCategories.push_back(allTags[i]);
    }
    g_tasteRequired.clear();
    for (size_t i = 0; i < kTasteTags.size(); i++) {
        if (g_tasteTagSelected[i]) g_tasteRequired.push_back(kTasteTags[i]);
    }

    // === 规划按钮 ===
    Rectangle planBtnR = {(float)(px + pw - pad - 80), (float)y, 80, 28};
    bool planClicked = widgets::Button(planBtnR, "开始规划", F(12));
    widgets::DrawStr("多方案贪心算法", px + pad, y + 6, F(12), theme::Current().text_secondary);
    y += 38;

    // === 生成多方案 ===
    if (planClicked || !g_tourPlans.empty()) {
        if (!hasUserLoc) {
            widgets::DrawStr("请先在地图上设置我的位置", px + pad, y, F(13), theme::Current().text_dim);
            g_tourPlans.clear();
            return;
        }
        if (requiredCategories.empty() && !g_tourHasOther) {
            widgets::DrawStr("请至少选择一个类别或开启不限种类", px + pad, y, F(13), theme::Current().text_dim);
            g_tourPlans.clear();
            return;
        }

        if (planClicked) {
            g_tourPlans.clear();
            s_tourScrollOffsets.clear();
            g_tourShowMapPlan = 0;

            int minR = requiredCategories.empty() ? g_tourMinRestaurants : g_tourMinRestaurants;

            // 获取用户画像
            auto userFavs = services::GetFavorites().List();
            services::UserProfile profile = services::GetRecommend().BuildProfileFromFavorites(restaurants, userFavs);

            // 方案 1：距离优先
            auto distScoreFn = [&](const Restaurant& r) -> double {
                return TagMatchScore(r, g_tasteRequired) * 0.5 + TasteScore(r, profile) * (g_tourUseProfile ? 0.5 : 0.0);
            };
            g_tourPlans.push_back(GreedyTour(restaurants, requiredCategories, g_tourHasOther, minR,
                                             uLat, uLng, g_tourTimeLimit, distScoreFn));

            // 方案 2：口味优先
            auto tasteScoreFn = [&](const Restaurant& r) -> double {
                return TagMatchScore(r, g_tasteRequired) * 1.5 + TasteScore(r, profile) * (g_tourUseProfile ? 0.8 : 0.0);
            };
            auto shuffledCategories = requiredCategories;
            std::shuffle(shuffledCategories.begin(), shuffledCategories.end(), std::mt19937(std::random_device{}()));
            g_tourPlans.push_back(GreedyTour(restaurants, shuffledCategories, g_tourHasOther, minR,
                                             uLat, uLng, g_tourTimeLimit, tasteScoreFn));

            // 方案 3：综合平衡
            auto balancedScoreFn = [&](const Restaurant& r) -> double {
                float tagMatch = TagMatchScore(r, g_tasteRequired);
                float profileMatch = g_tourUseProfile ? TasteScore(r, profile) : 0.5f;
                float ratingScore = r.rating / 5.0f;
                float costScore = r.avgCost < 100 ? 0.8f : 0.3f;
                return tagMatch * 0.4 + profileMatch * 0.3 + ratingScore * 0.2 + costScore * 0.1;
            };
            g_tourPlans.push_back(GreedyTour(restaurants, requiredCategories, g_tourHasOther, minR,
                                             uLat, uLng, g_tourTimeLimit, balancedScoreFn));

            // 计算每个方案的评分
            for (auto& plan : g_tourPlans) {
                if (plan.tourIds.empty()) { plan.score = 0.0f; continue; }
                int requiredCnt = requiredCategories.empty() ? g_tourMinRestaurants : (int)requiredCategories.size();
                float coverScore = (float)plan.tourIds.size() / std::max(requiredCnt, 1);
                float timeScore = plan.totalMinutes < g_tourTimeLimit ? 1.0f : (float)g_tourTimeLimit / plan.totalMinutes;
                float avgRating = 0.0f, avgTaste = 0.0f;
                for (int id : plan.tourIds) {
                    const Restaurant* r = FindRestaurant(restaurants, id);
                    if (r) {
                        avgRating += r->rating / 5.0f;
                        avgTaste += TagMatchScore(*r, g_tasteRequired);
                    }
                }
                avgRating /= plan.tourIds.size();
                avgTaste /= plan.tourIds.size();
                plan.score = coverScore * 0.35f + timeScore * 0.25f + avgRating * 0.2f + avgTaste * 0.2f;
            }

            // 按评分排序，去重
            std::sort(g_tourPlans.begin(), g_tourPlans.end(),
                      [](const TourPlan& a, const TourPlan& b) { return a.score > b.score; });
            g_tourPlans.erase(std::unique(g_tourPlans.begin(), g_tourPlans.end(),
                              [](const TourPlan& a, const TourPlan& b) { return a.tourIds == b.tourIds; }),
                              g_tourPlans.end());

            s_tourScrollOffsets.assign(g_tourPlans.size(), 0.0f);

            // 默认显示第一个方案路线
            UpdateTourMapPolyline(uLat, uLng, restaurants, 0);
        }

        // === 显示多方案结果 ===
        if (g_tourPlans.empty() || g_tourPlans[0].tourIds.empty()) {
            widgets::DrawStr("无法规划，请调整条件", px + pad, y, F(13), theme::Current().text_dim);
            return;
        }

        // 显示方案数量
        char planCountBuf[32];
        std::snprintf(planCountBuf, sizeof(planCountBuf), "共 %d 个方案", (int)g_tourPlans.size());
        widgets::DrawStr(planCountBuf, px + pad, y, F(14), theme::Current().text_accent);
        y += 24;

        for (size_t pi = 0; pi < g_tourPlans.size(); pi++) {
            const auto& plan = g_tourPlans[pi];

            // 方案标题
            const char* planLabel = pi == 0 ? "★ 方案一 (最佳)" : (pi == 1 ? "★ 方案二" : "★ 方案三");
            Rectangle planHdr = {(float)(px + pad), (float)y, (float)(pw - 2 * pad), 24};
            Color hdrFill = pi == 0 ? theme::Current().accent_soft : theme::Current().bg_inset;
            DrawRectangleRounded(planHdr, 0.2f, 4, hdrFill);

            char scoreBuf[96];
            const char* modeName = (g_routeTravelMode == services::TravelMode::Walking) ? "步行" : "驾车";
            std::snprintf(scoreBuf, sizeof(scoreBuf), "%s  [%s] %d分钟 | %d家店 | 推荐%.0f%%",
                          planLabel, modeName, plan.totalMinutes, (int)plan.tourIds.size(), plan.score * 100.0f);
            widgets::DrawStr(scoreBuf, (int)planHdr.x + 8, (int)planHdr.y + 4, F(11), theme::Current().text_primary);

            // 显示路线按钮
            Rectangle showMapR = {(float)(px + pw - pad - 84), (float)y, 76, 24};
            bool isShowing = (int)pi == g_tourShowMapPlan;
            if (isShowing) {
                DrawRectangleRounded(showMapR, 0.2f, 4, theme::Current().accent);
                widgets::DrawStrCenter("已选中", (int)showMapR.x, (int)showMapR.y,
                                       (int)showMapR.width, (int)showMapR.height, F(10), theme::Current().bg_dark);
            } else {
                if (widgets::Button(showMapR, "导航路线", F(10))) {
                    g_tourShowMapPlan = (int)pi;
                    UpdateTourMapPolyline(uLat, uLng, restaurants, (int)pi);
                }
            }
            y += 28;

            // 路线节点
            std::string pathStr;
            for (size_t i = 0; i < plan.pathNodes.size(); i++) {
                if (i) pathStr += " → ";
                pathStr += plan.pathNodes[i];
            }
            widgets::WrapText(pathStr.c_str(), px + pad + 4, y, pw - 2 * pad - 8, F(11), theme::Current().text_secondary);
            y += 28;

            // 门店列表（不使用共享滚动，简单固定高度显示）
            float cardY = (float)y;
            int cardCount = (int)plan.tourIds.size();
            int cardDrawCount = std::min(cardCount, 5); // 最多显示 5 个
            for (int ci = 0; ci < cardDrawCount; ci++) {
                int id = plan.tourIds[ci];
                const Restaurant* r = FindRestaurant(restaurants, id);
                if (!r) continue;
                Rectangle card = {(float)(px + pad + 4), cardY, (float)(pw - 2 * pad - 8), 22};
                DrawRectangleRounded(card, 0.1f, 4, theme::Current().bg_card);
                widgets::DrawStr(r->name.c_str(), (int)card.x + 6, (int)card.y + 4, F(12), theme::Current().text_primary);
                widgets::DrawStrRight(r->category.c_str(), (int)card.x + (int)card.width - 6, (int)card.y + 4, F(10), theme::Current().text_dim);
                cardY += 24;
            }
            if (cardCount > 5) {
                char more[32];
                std::snprintf(more, sizeof(more), "... 共 %d 家店", cardCount);
                widgets::DrawStr(more, px + pad + 10, (int)cardY, F(11), theme::Current().text_dim);
                cardY += 20;
            }
            y = (int)cardY + 4;

            // 方案分隔线
            if (pi < g_tourPlans.size() - 1) {
                DrawLineEx({(float)(px + pad), (float)y}, {(float)(px + pw - pad), (float)y}, 1.0f, theme::Current().divider);
                y += 4;
            }
        }
    } else {
        widgets::DrawStr("选择类别与口味后点击开始规划", px + pad, y, F(13), theme::Current().text_dim);
    }
}

// 更新地图上的路线折线（逐段调用高德 API 获取真实道路路径）
static void UpdateTourMapPolyline(double uLat, double uLng,
                                   const std::vector<Restaurant>& restaurants,
                                   int planIndex) {
    if (planIndex < 0 || planIndex >= (int)g_tourPlans.size()) return;
    const auto& plan = g_tourPlans[planIndex];
    g_currentRoutePolyline.clear();
    if (plan.tourIds.empty()) return;

    services::TravelMode mode = g_routeTravelMode;
    double fromLat = uLat, fromLng = uLng;
    for (int id : plan.tourIds) {
        const Restaurant* r = FindRestaurant(restaurants, id);
        if (!r) continue;

        // 调用高德 API 获取 real road-following polyline
        auto seg = services::GetRoute().GetRoutePolyline(fromLat, fromLng, r->lat, r->lng, mode);
        if (!seg.empty()) {
            for (const auto& p : seg) {
                g_currentRoutePolyline.push_back({p.lat, p.lng});
            }
        } else {
            // API 失败时退回到直线连接
            g_currentRoutePolyline.push_back({fromLat, fromLng});
            g_currentRoutePolyline.push_back({r->lat, r->lng});
        }
        fromLat = r->lat;
        fromLng = r->lng;
    }
}

// --- 路线页面 ---
static void DrawRoute(const std::vector<Restaurant>& restaurants, const MapView& map) {
    int px = layout::RightX();
    int py = layout::RightY();
    int pw = layout::RightW();
    DrawRectangle(px, py, pw, layout::RightH(), theme::Current().bg_panel);
    DrawLineEx({(float)px, (float)py}, {(float)px, (float)(py + layout::RightH())}, 1.0f, theme::Current().border);
    PanelHeader("规划");

    int contentY, visibleH;
    Rectangle contentArea;
    BeginContent(contentY, visibleH, contentArea);

    int y = contentY;

    // 标签页：搜索地点 / 收藏店面 / 智能推荐 / 一日游
    const char* tabs[] = {"搜索地点", "收藏店面", "智能推荐", "一日游"};
    int bw = (pw - 2 * PanelPad() - 18) / 4;
    for (int i = 0; i < 4; i++) {
        Rectangle br = {(float)(px + PanelPad() + i * (bw + 6)), (float)y, (float)bw, 26};
        if (widgets::ToggleButton(br, tabs[i], g_routeTab == i)) g_routeTab = i;
    }
    y += 34;

    // 出行方式切换：步行 / 驾车
    widgets::DrawStr("出行方式", px + PanelPad(), y, F(13), theme::Current().text_primary);
    const char* modes[] = {"驾车", "步行"};
    int modeBw = (pw - 2 * PanelPad() - 6) / 2;
    for (int i = 0; i < 2; i++) {
        services::TravelMode mode = (i == 0) ? services::TravelMode::Driving
                                              : services::TravelMode::Walking;
        Rectangle br = {(float)(px + PanelPad() + i * (modeBw + 6)), (float)(y + 18), (float)modeBw, 24};
        if (widgets::ToggleButton(br, modes[i], g_routeTravelMode == mode)) {
            g_routeTravelMode = mode;
        }
    }
    y += 54;

    // 用户位置
    double uLat = 0.0, uLng = 0.0;
    bool hasUserLoc = map.HasUserLocation();
    if (hasUserLoc) map.GetUserLocation(uLat, uLng);

    int areaH = (py + layout::RightH()) - y;

    if (g_routeTab == 0) {
        DrawRouteSearch(restaurants, px, y, pw, areaH, uLat, uLng, hasUserLoc);
    } else if (g_routeTab == 1) {
        DrawRouteFavorites(restaurants, px, y, pw, areaH, uLat, uLng, hasUserLoc);
    } else if (g_routeTab == 2) {
        DrawRouteRecommend(restaurants, px, y, pw, areaH, uLat, uLng, hasUserLoc);
    } else {
        DrawRouteOneDayTour(restaurants, px, y, pw, areaH, uLat, uLng, hasUserLoc);
    }

    EndContent(contentY, visibleH, visibleH);
}

// --- 覆盖层：选项框 / 详情 / 导航 ---
static void DrawContextMenu(const Restaurant& r) {
    int px = layout::RightX();
    int py = layout::RightY();
    int pw = layout::RightW();
    int ph = layout::RightH();

    // 半透明遮罩
    DrawRectangle(px, py, pw, ph, {0, 0, 0, 160});

    // 弹窗
    int w = (int)(pw * 0.75f);
    if (w < S(260)) w = S(260);
    int h = S(220);
    int x = px + (pw - w) / 2;
    int y = py + (ph - h) / 2;
    Rectangle dlgR = {(float)x, (float)y, (float)w, (float)h};
    widgets::DrawCardShadow(dlgR, theme::Current().bg_panel, theme::Current().border, 0.12f, S(10));

    // 标题
    widgets::DrawStrCenter(r.name.c_str(), x, y + S(18), w, S(30), F(20), theme::Current().text_primary);

    // 两个主按钮
    int btnW = (w - S(32)) / 2;
    int btnH = S(44);
    Rectangle detailBtnR = {(float)(x + S(10)), (float)(y + S(70)), (float)btnW, (float)btnH};
    Rectangle navBtnR = {(float)(x + S(20) + btnW), (float)(y + S(70)), (float)btnW, (float)btnH};

    if (widgets::Button(detailBtnR, "查看详情", F(16))) {
        g_overlay = Overlay::Detail;
        g_overlayReturnTarget = Overlay::ContextMenu;
    }
    if (widgets::Button(navBtnR, "导航去这里", F(16))) {
        g_overlay = Overlay::Route;
        g_overlayReturnTarget = Overlay::ContextMenu;
        g_routeTo = r.id;
    s_lastRouteTo = -1;

    // 一日游状态初始化
    g_tourTimeLimit = 120;
    g_tourUseProfile = true;
    g_tourPlans.clear();
    g_tasteTagSelected.clear();
    g_tasteRequired.clear();
    g_tourMinRestaurants = 3;
    g_tourShowMapPlan = 0;
    s_tourScrollOffsets.clear();
}

    // 返回按钮
    Rectangle backR = {(float)(x + (w - btnW) / 2), (float)(y + h - S(60)), (float)btnW, (float)btnH};
    if (widgets::Button(backR, "返回", F(16))) {
        GoBackOverlay();
    }
}

static void DrawRouteOverlay(const Restaurant& r, const MapView& map) {
    int px = layout::RightX();
    int py = layout::RightY();
    int pw = layout::RightW();
    int ph = layout::RightH();

    DrawRectangle(px, py, pw, ph, theme::Current().bg_panel);
    DrawLineEx({(float)px, (float)py}, {(float)px, (float)(py + ph)}, 1.0f, theme::Current().border);

    // 顶部返回按钮
    Rectangle backR = {(float)(px + PanelPad()), (float)(py + S(10)), (float)S(60), (float)S(28)};
    if (widgets::Button(backR, "返回", F(13))) {
        GoBackOverlay();
    }

    widgets::DrawStr("导航", px + PanelPad() + S(70), py + S(14), F(18), theme::Current().text_primary);
    widgets::DrawHLine(px + PanelPad(), py + S(48), pw - 2 * PanelPad(), theme::Current().divider);

    // 出行方式切换
    int y = py + S(60);
    widgets::DrawStr("出行方式", px + PanelPad(), y, F(13), theme::Current().text_primary);
    const char* modes[] = {"驾车", "步行"};
    int modeBw = (pw - 2 * PanelPad() - 6) / 2;
    for (int i = 0; i < 2; i++) {
        services::TravelMode mode = (i == 0) ? services::TravelMode::Driving
                                              : services::TravelMode::Walking;
        Rectangle br = {(float)(px + PanelPad() + i * (modeBw + 6)), (float)(y + 18), (float)modeBw, 24};
        if (widgets::ToggleButton(br, modes[i], g_routeTravelMode == mode)) {
            g_routeTravelMode = mode;
        }
    }
    y += 54;

    double uLat = 0.0, uLng = 0.0;
    bool hasUserLoc = map.HasUserLocation();
    if (hasUserLoc) map.GetUserLocation(uLat, uLng);

    int pad = PanelPad();
    if (hasUserLoc) {
        UpdateRoutePlan(uLat, uLng, r);
        y = DrawRouteSummary(px, y, pw);
        y += S(16);
    } else {
        widgets::DrawStr("请先在地图上设置我的位置", px + pad, y, F(14), theme::Current().text_dim);
        y += 30;
    }
}

// --- 公共 API ---
PanelAction Update(const std::vector<Restaurant>& restaurants,
                   int selectedId, int hoveredId) {
    g_clickedId = -1;
    g_requestUndo = false;

    // 将视图模式与选择同步
    if (selectedId != g_lastSelectedId) {
        g_lastSelectedId = selectedId;
        g_scroll = 0.0f;
        g_scrollTarget = 0.0f;
        g_mode = (selectedId >= 0) ? ViewMode::Detail : ViewMode::List;
    }

    Vector2 mouse = GetMousePosition();
    bool mouseOnPanel = (mouse.x >= layout::RightX() && mouse.x < layout::RightX() + layout::RightW()
                       && mouse.y >= layout::RightY() && mouse.y < layout::RightY() + layout::RightH());

    // 首页列表点击
    if (g_mode == ViewMode::List && chrome::CurrentPage() == NavPage::Home && mouseOnPanel
        && IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
        int contentY = layout::RightY() + S(52);
        int visibleH = (layout::RightY() + layout::RightH()) - contentY;

        for (size_t i = 0; i < restaurants.size(); i++) {
            const Restaurant& r = restaurants[i];
            int cy = (int)(contentY + i * (CardH() + CardGap()) - g_scroll);
            if (cy + CardH() < contentY || cy > contentY + visibleH) continue;
            Rectangle cardR = {(float)(layout::RightX() + PanelPad()), (float)cy,
                              (float)(layout::RightW() - 2 * PanelPad()), (float)CardH()};
            if (CheckCollisionPointRec(mouse, cardR)) {
                g_clickedId = r.id;
                break;
            }
        }
    }

    // 详情模式下的返回按钮
    if (g_mode == ViewMode::Detail && chrome::CurrentPage() == NavPage::Home
        && IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
        Rectangle backR = {(float)(layout::RightX() + PanelPad()), (float)(layout::RightY() + S(10)), (float)S(60), (float)S(28)};
        if (CheckCollisionPointRec(mouse, backR)) {
            g_clickedId = -2;
        }
    }

    // Ctrl+Z 撤销支持
    if (IsKeyDown(KEY_LEFT_CONTROL) && IsKeyPressed(KEY_Z)) {
        g_requestUndo = true;
    }

    PanelAction action;
    action.selectedId = g_clickedId;
    action.requestUndo = g_requestUndo;
    return action;
}

void Draw(const std::vector<Restaurant>& restaurants,
          int selectedId, int hoveredId, const MapView& map) {
    NavPage page = chrome::CurrentPage();

    // 仅在页面切换时重置滚动（以及首页详情模式），而不是每帧都重置，
    // 否则可滚动面板会跳回顶部
    static NavPage s_lastPage = NavPage::Home;
    if (page != s_lastPage) {
        s_lastPage = page;
        g_mode = ViewMode::List;
        g_scroll = 0.0f;
        g_scrollTarget = 0.0f;
        // 切换左侧导航时关闭覆盖层
        if (g_overlay != Overlay::None) CloseOverlay();
    }

    switch (page) {
        case NavPage::Home:
            if (g_mode == ViewMode::Detail && selectedId >= 0) {
                const Restaurant* r = FindRestaurant(restaurants, selectedId);
                if (r) DrawHomeDetail(*r);
                else DrawHomeList(restaurants, hoveredId);
            } else {
                if (g_detailPhoto.id != 0) {
                    UnloadTexture(g_detailPhoto);
                    g_detailPhoto = {0};
                    g_detailPhotoId = -1;
                }
                DrawHomeList(restaurants, hoveredId);
            }
            break;
        case NavPage::Filter:
            DrawFilter(restaurants, map);
            break;
        case NavPage::Favorites:
            DrawFavorites(restaurants, map);
            break;
        case NavPage::Ranking:
            DrawRanking(restaurants, map);
            break;
        case NavPage::Recommend:
            DrawRecommend(restaurants, map);
            break;
        case NavPage::Route:
            DrawRoute(restaurants, map);
            break;
        case NavPage::Settings:
            DrawSettings();
            break;
        default:
            break;
    }

    // 绘制覆盖层（选项框 / 详情 / 导航）
    if (g_overlay != Overlay::None && g_overlayId >= 0) {
        const Restaurant* r = FindRestaurant(restaurants, g_overlayId);
        if (r) {
            switch (g_overlay) {
                case Overlay::ContextMenu:
                    DrawContextMenu(*r);
                    break;
                case Overlay::Detail:
                    DrawHomeDetail(*r, true);
                    break;
                case Overlay::Route:
                    DrawRouteOverlay(*r, map);
                    break;
                default:
                    break;
            }
        } else {
            CloseOverlay();
        }
    }
}

void Cleanup() {
    if (g_detailPhoto.id != 0) {
        UnloadTexture(g_detailPhoto);
        g_detailPhoto = {0};
        g_detailPhotoId = -1;
    }
}

const std::vector<RoutePoint>& CurrentRoutePolyline() {
    return g_currentRoutePolyline;
}

bool IsRouteOverlayActive() {
    return g_overlay == Overlay::Route;
}

} // namespace detail_panel
