// FoodExplorer - 地图视图：瓦片渲染器，支持平移 & 缩放
// 实现 Web Mercator（EPSG:3857）坐标转换。
// 成功标准：瓦片在正确位置渲染，鼠标滚轮平滑缩放，左键拖拽平移地图

#pragma once
#include "raylib.h"
#include <vector>

struct RoutePoint {
    double lat = 0.0;
    double lng = 0.0;
};

class MapView {
public:
    MapView(int screenWidth, int screenHeight);
    ~MapView();

    // 每帧：处理输入（平移/缩放）
    void Update();

    // 渲染可见瓦片
    void Draw() const;

    // 在地图上绘制路线折线
    void DrawRoute(const std::vector<RoutePoint>& polyline, Color color, float thickness = 4.0f) const;

    // 地理坐标转屏幕像素
    Vector2 LatLngToScreen(double lat, double lng) const;

    // 屏幕像素转地理坐标
    void ScreenToLatLng(Vector2 screen, double &lat, double &lng) const;

    // 用户位置（点击地图设置）
    void SetUserLocation(double lat, double lng);
    void GetUserLocation(double &lat, double &lng) const;
    bool HasUserLocation() const;

    // 最近一次左键拖拽是否确实移动了地图（用于区分拖拽和点击）
    bool DidJustDrag() const;

    // 中心控制
    void SetCenter(double lat, double lng);
    void SetZoom(double z);

    // 设置屏幕空间原点（地图区域在窗口内的左上角）
    void SetOrigin(int x, int y);

    // 调整地图渲染区域大小（窗口缩放时调用）
    void Resize(int w, int h);

    double GetZoom() const { return zoom_; }

private:
    // 从缓存加载瓦片纹理
    Texture2D GetTile(int z, int x, int y) const;

    // 加载瓦片并在失败时回退到低缩放级别；srcRect 指示使用纹理的哪一部分
    Texture2D GetTileWithFallback(int z, int x, int y, Rectangle &srcRect) const;

    // 地图状态
    double centerLat_ = 30.0100;  // 舟山中心
    double centerLng_ = 122.1050;
    double zoom_      = 11.0;     // 小数缩放级别，用于平滑缩放

    // 用户位置
    double userLat_ = 30.0100;
    double userLng_ = 122.1050;
    bool   hasUserLocation_ = true; // 初始默认城市中心

    // 屏幕尺寸（地图区域大小，非全窗口）
    int screenW_;
    int screenH_;

    // 屏幕空间原点（地图区域在窗口内的左上角）
    int originX_ = 0;
    int originY_ = 0;

    // 平移偏移（屏幕空间像素，叠加到中心点上）
    Vector2 panOffset_   = {0, 0};
    bool   isDragging_  = false;
    bool   didDrag_     = false;
    Vector2 dragStartMouse_ = {0, 0};
    Vector2 dragStartPan_    = {0, 0};

    // 瓦片纹理缓存：键 = (uint64_t(z) << 40) | (uint64_t(x) << 20) | y
    // x 和 y 各分配 20 位，z <= 20 时足够
    struct TileCache;
    TileCache *cache_;
};
