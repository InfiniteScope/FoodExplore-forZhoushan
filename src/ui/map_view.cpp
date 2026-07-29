// FoodExplorer - 地图视图实现
// Web Mercator 瓦片渲染，支持平滑缩放和拖拽平移

#include "ui/map_view.h"
#include "raylib.h"
#include <cmath>
#include <cstdio>
#include <unordered_map>

// ============================================================
// Web Mercator 投影（EPSG:3857）
// 将球面经纬度坐标映射为平面世界像素坐标，是网络地图的标准投影。
//
// 核心公式：
//   x = (lng + 180) / 360 * 2^z * 256
//   y = (1 - ln(tan(lat) + 1/cos(lat)) / π) / 2 * 2^z * 256
//
// 参数说明：
//   z      缩放级别（0~20），世界地图在 z=0 时是单张 256×256 的瓦片
//   2^z    该级别下的瓦片总数（每维度）
//   256    单张瓦片的像素尺寸
//   2^z*256 该级别下整个世界的像素总数
//
// 注意事项：
//   - 该投影在南北极附近会严重拉伸，高纬度（>85°）需要特殊处理
//   - AMap 使用的是 GCJ-02 坐标系，此处直接使用原始坐标与地图瓦片匹配
// ============================================================
static inline double LngToWorldX(double lng, double z) {
    return (lng + 180.0) / 360.0 * std::pow(2.0, z) * 256.0;
}

static inline double LatToWorldY(double lat, double z) {
    double rad = lat * 3.14159265358979323846 / 180.0;
    double n   = std::pow(2.0, z);
    return (1.0 - std::log(std::tan(rad) + 1.0 / std::cos(rad)) / 3.14159265358979323846) / 2.0 * n * 256.0;
}

// ---------------------------------------------------------------------------
// 瓦片缓存（pimpl 模式使头文件保持简洁）
// ---------------------------------------------------------------------------
struct MapView::TileCache {
    std::unordered_map<unsigned long long, Texture2D> entries;
};

// ---------------------------------------------------------------------------
// 构造函数 / 析构函数
// ---------------------------------------------------------------------------
MapView::MapView(int w, int h)
    : screenW_(w), screenH_(h), cache_(new TileCache()) {}

MapView::~MapView() {
    for (auto &[key, tex] : cache_->entries) {
        if (tex.id != 0) UnloadTexture(tex);
    }
    delete cache_;
}

// ---------------------------------------------------------------------------
// 输入处理
// ---------------------------------------------------------------------------
void MapView::Update() {
    // 将鼠标坐标从屏幕空间转换到地图区域本地空间
    Vector2 mouse = GetMousePosition();
    mouse.x -= originX_;
    mouse.y -= originY_;

    // 光标在地图区域外时忽略输入
    if (mouse.x < 0 || mouse.x > screenW_ || mouse.y < 0 || mouse.y > screenH_) {
        isDragging_ = false;
        return;
    }

    // --- 左键拖拽平移 ---
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        isDragging_ = true;
        didDrag_ = false;
        dragStartMouse_ = mouse;
        dragStartPan_   = panOffset_;
    }
    if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
        isDragging_ = false;
    }
    if (isDragging_) {
        panOffset_.x = dragStartPan_.x + (mouse.x - dragStartMouse_.x);
        panOffset_.y = dragStartPan_.y + (mouse.y - dragStartMouse_.y);
        float moved = std::sqrt((mouse.x - dragStartMouse_.x) * (mouse.x - dragStartMouse_.x) +
                                (mouse.y - dragStartMouse_.y) * (mouse.y - dragStartMouse_.y));
        if (moved > 3.0f) didDrag_ = true;
    }

    // --- 鼠标滚轮缩放（保持光标下的地理点不动）---
    float wheel = GetMouseWheelMove();
    if (wheel != 0.0f) {
        double oldZoom = zoom_;
        zoom_ += wheel * 0.3;
        if (zoom_ < 10.0) zoom_ = 10.0;
        if (zoom_ > 12.9) zoom_ = 12.9;

        // 调整平移偏移，使光标下的地理点保持不变
        double scaleChange = std::pow(2.0, zoom_ - oldZoom);
        double cx = screenW_ / 2.0;
        double cy = screenH_ / 2.0;
        panOffset_.x = (float)((panOffset_.x + cx - mouse.x) * scaleChange - cx + mouse.x);
        panOffset_.y = (float)((panOffset_.y + cy - mouse.y) * scaleChange - cy + mouse.y);
    }
}

// ---------------------------------------------------------------------------
// 坐标转换
// ---------------------------------------------------------------------------
Vector2 MapView::LatLngToScreen(double lat, double lng) const {
    double wpX  = LngToWorldX(lng, zoom_);
    double wpY  = LatToWorldY(lat, zoom_);
    double cwpX = LngToWorldX(centerLng_, zoom_);
    double cwpY = LatToWorldY(centerLat_, zoom_);

    return {
        (float)((wpX - cwpX) + screenW_ / 2.0 + panOffset_.x + originX_),
        (float)((wpY - cwpY) + screenH_ / 2.0 + panOffset_.y + originY_)
    };
}

void MapView::ScreenToLatLng(Vector2 screen, double &lat, double &lng) const {
    // 将屏幕坐标转换到地图区域本地空间
    double sx = screen.x - originX_;
    double sy = screen.y - originY_;
    double cwpX = LngToWorldX(centerLng_, zoom_);
    double cwpY = LatToWorldY(centerLat_, zoom_);
    double wpX  = sx - screenW_ / 2.0 - panOffset_.x + cwpX;
    double wpY  = sy - screenH_ / 2.0 - panOffset_.y + cwpY;

    double n = std::pow(2.0, zoom_);
    lng = wpX / (n * 256.0) * 360.0 - 180.0;

    double r = (1.0 - wpY / (n * 256.0) * 2.0) * 3.14159265358979323846;
    lat = std::atan(std::sinh(r)) * 180.0 / 3.14159265358979323846;
}

// ---------------------------------------------------------------------------
// 瓦片纹理加载与缓存
// ---------------------------------------------------------------------------
Texture2D MapView::GetTile(int z, int x, int y) const {
    unsigned long long key = ((unsigned long long)z << 40) |
                             ((unsigned long long)x << 20) |
                             (unsigned long long)y;
    auto it = cache_->entries.find(key);
    if (it != cache_->entries.end()) return it->second;

    char path[256];
    std::snprintf(path, sizeof(path), "resources/map_tiles/%d/%d/%d.png", z, x, y);
    if (FileExists(path)) {
        // 高德对海洋/空白区域返回约179字节的透明占位符，
        // 跳过它们以显示背景色而非黑色空白纹理
        if (GetFileLength(path) < 300) {
            return {0};
        }
        Texture2D tex = LoadTexture(path);
        cache_->entries[key] = tex;
        return tex;
    }
    return {0};
}

Texture2D MapView::GetTileWithFallback(int z, int x, int y, Rectangle &srcRect) const {
    Texture2D tex = GetTile(z, x, y);
    if (tex.id != 0) {
        srcRect = {0, 0, (float)tex.width, (float)tex.height};
        return tex;
    }

    // 尝试回退到更低缩放级别的瓦片
    for (int fallbackZ = z - 1; fallbackZ >= 10; fallbackZ--) {
        int scale = 1 << (z - fallbackZ);
        int parentX = x / scale;
        int parentY = y / scale;
        Texture2D parent = GetTile(fallbackZ, parentX, parentY);
        if (parent.id != 0) {
            // 计算子瓦片对应父瓦片的哪个象限
            int offsetX = x % scale;
            int offsetY = y % scale;
            float quadSize = (float)parent.width / scale;
            srcRect = {(float)(offsetX * quadSize), (float)(offsetY * quadSize), quadSize, quadSize};
            return parent;
        }
    }

    return {0};
}

// ---------------------------------------------------------------------------
// 渲染
// ---------------------------------------------------------------------------
void MapView::Draw() const {
    // 使用 ceil 以加载更高分辨率的瓦片并缩小渲染，保持小数缩放级别时的清晰度
    int zInt = (int)std::ceil(zoom_);
    if (zInt < 10) zInt = 10;
    if (zInt > 13) zInt = 13;

    double scale = std::pow(2.0, zoom_ - zInt);

    // 小数缩放级别下的中心点世界像素
    double cwpX = LngToWorldX(centerLng_, zoom_);
    double cwpY = LatToWorldY(centerLat_, zoom_);

    // 地图区域本地中心（含平移偏移）
    double centerX = screenW_ / 2.0 + panOffset_.x;
    double centerY = screenH_ / 2.0 + panOffset_.y;

    // 地图区域左上角在小数缩放级别下的世界像素
    double tlWpX = cwpX - centerX;
    double tlWpY = cwpY - centerY;

    double tileSize = 256.0 * scale;
    int startTx = (int)std::floor(tlWpX / tileSize);
    int startTy = (int)std::floor(tlWpY / tileSize);
    int endTx   = (int)std::floor((tlWpX + screenW_) / tileSize);
    int endTy   = (int)std::floor((tlWpY + screenH_) / tileSize);

    int n = 1 << zInt;

    // 裁剪到地图区域，防止瓦片渗透到面板中
    BeginScissorMode(originX_, originY_, screenW_, screenH_);

    for (int ty = startTy; ty <= endTy; ty++) {
        for (int tx = startTx; tx <= endTx; tx++) {
            int wx = ((tx % n) + n) % n;
            int wy = ty;
            if (wy < 0 || wy >= n) continue;

            Texture2D tex;
            Rectangle src;
            tex = GetTileWithFallback(zInt, wx, wy, src);
            if (tex.id == 0) continue;

            // 地图区域本地坐标，然后通过 origin 转换到屏幕坐标
            double tileWpX = tx * tileSize;
            double tileWpY = ty * tileSize;
            double sx = tileWpX - cwpX + centerX + originX_;
            double sy = tileWpY - cwpY + centerY + originY_;

            Rectangle dest = {
                (float)sx, (float)sy,
                (float)tileSize, (float)tileSize
            };
            DrawTexturePro(tex, src, dest, {0, 0}, 0.0f, WHITE);
        }
    }

    EndScissorMode();
}

// ---------------------------------------------------------------------------
// 用户位置
// ---------------------------------------------------------------------------
void MapView::SetUserLocation(double lat, double lng) {
    userLat_ = lat;
    userLng_ = lng;
    hasUserLocation_ = true;
}

void MapView::GetUserLocation(double &lat, double &lng) const {
    lat = userLat_;
    lng = userLng_;
}

bool MapView::HasUserLocation() const {
    return hasUserLocation_;
}

bool MapView::DidJustDrag() const {
    return didDrag_;
}

// ---------------------------------------------------------------------------
// 设置器
// ---------------------------------------------------------------------------
void MapView::SetCenter(double lat, double lng) {
    centerLat_ = lat;
    centerLng_ = lng;
    panOffset_ = {0, 0};
}

void MapView::SetZoom(double z) {
    zoom_ = z;
    if (zoom_ < 10.0) zoom_ = 10.0;
    if (zoom_ > 13.0) zoom_ = 13.0;
}

void MapView::SetOrigin(int x, int y) {
    originX_ = x;
    originY_ = y;
}

void MapView::Resize(int w, int h) {
    screenW_ = w;
    screenH_ = h;
}

// ---------------------------------------------------------------------------
// 路线渲染
// ---------------------------------------------------------------------------
void MapView::DrawRoute(const std::vector<RoutePoint>& polyline, Color color, float thickness) const {
    if (polyline.size() < 2) return;

    // 裁剪到地图区域
    BeginScissorMode(originX_, originY_, screenW_, screenH_);

    // 将路线绘制为一系列线段
    for (size_t i = 1; i < polyline.size(); i++) {
        Vector2 p1 = LatLngToScreen(polyline[i-1].lat, polyline[i-1].lng);
        Vector2 p2 = LatLngToScreen(polyline[i].lat, polyline[i].lng);
        
        // 只有至少一个端点可见时才绘制
        if (p1.x >= originX_ - 50 && p1.x <= originX_ + screenW_ + 50 &&
            p1.y >= originY_ - 50 && p1.y <= originY_ + screenH_ + 50) {
            DrawLineEx(p1, p2, thickness, color);
        }
    }

    EndScissorMode();
}
