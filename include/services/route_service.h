// FoodExplorer - 路线规划服务
// 使用高德 API 进行真实路网路线规划

#pragma once
#include "models/restaurant.h"
#include "ds/graph.h"
#include <string>
#include <vector>

namespace services {

// 出行方式
enum class TravelMode {
    Walking,  // 步行
    Driving   // 驾车
};

struct RoutePoint {
    double lat = 0.0;
    double lng = 0.0;
};

struct RoutePlan {
    bool reachable = false;
    int minutes = 0;
    double distance = 0.0;  // 距离单位：米
    std::vector<std::string> pathNodes;
    std::vector<int> restaurantIds;
    std::vector<RoutePoint> polyline;  // 用于渲染的路线坐标
};

class RouteService {
public:
    // 使用高德路线 API 计算两家餐厅间的最短路径（支持步行/驾车）
    RoutePlan ShortestRoute(const std::vector<Restaurant>& restaurants,
                            int fromId, int toId, TravelMode mode) const;

    // 从用户位置到某餐厅的路线规划，使用高德 API（支持步行/驾车）
    RoutePlan ShortestRouteFromUser(double userLat, double userLng,
                                    const Restaurant& to, TravelMode mode) const;

    // 两个商圈之间的最短路径（旧版，使用图数据）
    RoutePlan ShortestRoute(const ds::Graph& graph,
                            const std::vector<Restaurant>& restaurants,
                            const std::string& from, const std::string& to) const;

    // 某商圈在 maxMinutes 分钟内可达的所有餐厅
    std::vector<int> NearbyFood(const ds::Graph& graph,
                                const std::vector<Restaurant>& restaurants,
                                const std::string& from, int maxMinutes) const;

    // 一日游：从某商圈出发，访问至少一家每种必吃类别的餐厅
    RoutePlan OneDayTour(const ds::Graph& graph,
                         const std::vector<Restaurant>& restaurants,
                         const std::string& start,
                         const std::vector<std::string>& requiredCategories) const;

    // 使用高德 API 获取两点间的路线折线坐标（支持步行/驾车）
    std::vector<RoutePoint> GetRoutePolyline(double fromLat, double fromLng,
                                              double toLat, double toLng,
                                              TravelMode mode) const;

    // 根据出行方式返回平均速度（米/分钟），用于离线耗时估算
    static double SpeedMetersPerMinute(TravelMode mode);
};

RouteService& GetRoute();

} // namespace services
