// FoodExplorer - 右侧详情面板控制器
// 在首页渲染列表/详情，以及筛选/收藏/排行/推荐/路线的独立页面

#pragma once
#include "models/restaurant.h"
#include "ui/map_view.h"
#include <vector>

namespace detail_panel {

struct PanelAction {
    int selectedId = -1;   // -1 = 无变化, -2 = 清除选中, >=0 = 设置选中
    bool requestUndo = false;
};

// 在数据服务加载完成后调用一次
void Init();

// 每帧更新，返回主循环需要执行的动作
PanelAction Update(const std::vector<Restaurant>& restaurants, int selectedId, int hoveredId);

void Draw(const std::vector<Restaurant>& restaurants, int selectedId, int hoveredId,
          const MapView& map = MapView(0, 0));

// 重置视图模式为列表（离开详情页时使用）
void Reset();

// 清理缓存资源
void Cleanup();

// 当前路线折线数据，用于地图叠加显示（仅在路线页面活跃时有效）
const std::vector<RoutePoint>& CurrentRoutePolyline();

// 当前是否处于导航覆盖层（用于地图绘制路线折线）
bool IsRouteOverlayActive();

} // namespace detail_panel
