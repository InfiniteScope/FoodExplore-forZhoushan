// FoodExplorer - 路线规划服务实现
// 使用高德 API 进行真实路网路线规划

#include "services/route_service.h"
#include "utils/http_client.h"
#include <unordered_set>
#include <limits>
#include <algorithm>
#include <sstream>
#include <regex>
#include <cmath>
#include <cstdlib>

namespace services {

// 高德 API 配置
static const std::string DRIVING_ROUTE_URL = "https://restapi.amap.com/v3/direction/driving";
static const std::string WALKING_ROUTE_URL = "https://restapi.amap.com/v3/direction/walking";

static std::string RouteUrl(TravelMode mode) {
    return (mode == TravelMode::Walking) ? WALKING_ROUTE_URL : DRIVING_ROUTE_URL;
}

double RouteService::SpeedMetersPerMinute(TravelMode mode) {
    // 步行约 5 km/h = 83.33 m/min；驾车约 40 km/h = 666.67 m/min
    return (mode == TravelMode::Walking) ? (5000.0 / 60.0) : (40000.0 / 60.0);
}

// 解析高德路线响应，提取折线和耗时
static bool ParseAMapRoute(const std::string& json, 
                           std::vector<RoutePoint>& polyline,
                           int& duration, double& distance) {
    polyline.clear();
    duration = 0;
    distance = 0.0;
    
    // 剔除 json 中所有 "tmcs" 数组（其内含 polyline 会导致路线重复）
    std::string cleanJson = json;
    size_t tmcsPos = 0;
    while ((tmcsPos = cleanJson.find("\"tmcs\"")) != std::string::npos) {
        size_t arrStart = cleanJson.find('[', tmcsPos);
        if (arrStart == std::string::npos) break;
        int depth = 0;
        size_t arrEnd = arrStart;
        for (size_t i = arrStart; i < cleanJson.size(); i++) {
            if (cleanJson[i] == '[') depth++;
            else if (cleanJson[i] == ']') { depth--; if (depth == 0) { arrEnd = i; break; } }
        }
        cleanJson.erase(tmcsPos, arrEnd - tmcsPos + 1);
    }

    // 解析第一条路径的耗时和距离
    std::regex durationRegex("\"duration\":\"(\\d+)\"");
    std::regex distanceRegex("\"distance\":\"(\\d+)\"");
    std::smatch match;
    
    if (std::regex_search(json, match, durationRegex)) {
        duration = std::stoi(match[1].str());
    }
    if (std::regex_search(json, match, distanceRegex)) {
        distance = std::stoi(match[1].str());
    }

    // 只提取第一个 path 里 steps 中的 polyline（tmcs 已剔除，path 级概览 polyline 被跳过）
    size_t pathsPos = cleanJson.find("\"paths\"");
    if (pathsPos == std::string::npos) return false;

    size_t stepsPos = cleanJson.find("\"steps\"", pathsPos);
    if (stepsPos == std::string::npos) return false;

    size_t bracketCount = 0;
    size_t stepsEnd = stepsPos;
    for (size_t i = stepsPos; i < cleanJson.size(); i++) {
        if (cleanJson[i] == '[') bracketCount++;
        else if (cleanJson[i] == ']') {
            if (bracketCount > 0) bracketCount--;
            if (bracketCount == 0) { stepsEnd = i; break; }
        }
    }

    std::string stepsJson = cleanJson.substr(stepsPos, stepsEnd - stepsPos + 1);
    std::regex polylineRegex("\"polyline\":\"([^\"]+)\"");
    for (auto it = std::sregex_iterator(stepsJson.begin(), stepsJson.end(), polylineRegex),
              end = std::sregex_iterator(); it != end; ++it) {
        std::string polylineStr = (*it)[1].str();
        std::stringstream ss(polylineStr);
        std::string coord;
        while (std::getline(ss, coord, ';')) {
            size_t commaPos = coord.find(',');
            if (commaPos != std::string::npos) {
                double lng = std::stod(coord.substr(0, commaPos));
                double lat = std::stod(coord.substr(commaPos + 1));
                polyline.push_back({lat, lng});
            }
        }
    }

    return !polyline.empty();
}

std::vector<RoutePoint> RouteService::GetRoutePolyline(double fromLat, double fromLng,
                                                         double toLat, double toLng,
                                                         TravelMode mode) const {
    std::vector<RoutePoint> polyline;

    // 仅使用当前进程环境中的个人 Key，不编译到发行文件中。
    const char* configuredKey = std::getenv("AMAP_ROUTE_API_KEY");
    if (!configuredKey) return polyline;
    const std::string key(configuredKey);
    if (key.size() != 32 || key.find_first_not_of("0123456789abcdefABCDEF") != std::string::npos) {
        return polyline;
    }

    // 构建高德 API URL（步行/驾车）
    std::ostringstream urlStream;
    urlStream << RouteUrl(mode) << "?"
              << "key=" << key
              << "&origin=" << fromLng << "," << fromLat
              << "&destination=" << toLng << "," << toLat
              << "&extensions=all"
              << "&output=json";

    auto response = http::Get(urlStream.str());

    if (response.success) {
        int duration = 0;
        double distance = 0.0;
        ParseAMapRoute(response.body, polyline, duration, distance);
    }

    return polyline;
}

RoutePlan RouteService::ShortestRoute(const std::vector<Restaurant>& restaurants,
                                       int fromId, int toId, TravelMode mode) const {
    RoutePlan plan;

    // 查找餐厅
    const Restaurant* from = nullptr;
    const Restaurant* to = nullptr;
    for (const auto& r : restaurants) {
        if (r.id == fromId) from = &r;
        if (r.id == toId) to = &r;
    }

    if (!from || !to) return plan;

    // 从高德 API 获取路线
    plan.polyline = GetRoutePolyline(from->lat, from->lng, to->lat, to->lng, mode);

    if (!plan.polyline.empty()) {
        plan.reachable = true;
        // 从折线估算耗时
        double totalDistance = 0.0;
        for (size_t i = 1; i < plan.polyline.size(); i++) {
            double dlat = plan.polyline[i].lat - plan.polyline[i-1].lat;
            double dlng = plan.polyline[i].lng - plan.polyline[i-1].lng;
            totalDistance += std::sqrt(dlat * dlat + dlng * dlng) * 111000.0; // 粗略米数
        }
        double speed = SpeedMetersPerMinute(mode);
        plan.minutes = (int)(totalDistance / speed);
        plan.distance = totalDistance;
    }

    return plan;
}

RoutePlan RouteService::ShortestRouteFromUser(double userLat, double userLng,
                                               const Restaurant& to, TravelMode mode) const {
    RoutePlan plan;
    plan.polyline = GetRoutePolyline(userLat, userLng, to.lat, to.lng, mode);

    if (!plan.polyline.empty()) {
        plan.reachable = true;
        double totalDistance = 0.0;
        for (size_t i = 1; i < plan.polyline.size(); i++) {
            double dlat = plan.polyline[i].lat - plan.polyline[i-1].lat;
            double dlng = plan.polyline[i].lng - plan.polyline[i-1].lng;
            totalDistance += std::sqrt(dlat * dlat + dlng * dlng) * 111000.0;
        }
        double speed = SpeedMetersPerMinute(mode);
        plan.minutes = (int)(totalDistance / speed);
        plan.distance = totalDistance;
        plan.pathNodes.push_back("我的位置");
        plan.pathNodes.push_back(to.name);
        plan.restaurantIds.push_back(to.id);
    }

    return plan;
}

RoutePlan RouteService::ShortestRoute(const ds::Graph& graph,
                                        const std::vector<Restaurant>& restaurants,
                                        const std::string& from, const std::string& to) const {
    RoutePlan plan;
    auto result = graph.ShortestPath(from, to);
    if (!result.reachable) return plan;

    plan.reachable = true;
    plan.minutes = result.minutes;
    plan.pathNodes = result.path;

    std::unordered_set<std::string> nodeSet(result.path.begin(), result.path.end());
    for (const auto& r : restaurants) {
        if (nodeSet.count(r.district)) plan.restaurantIds.push_back(r.id);
    }
    return plan;
}

std::vector<int> RouteService::NearbyFood(const ds::Graph& graph,
                                           const std::vector<Restaurant>& restaurants,
                                           const std::string& from, int maxMinutes) const {
    std::vector<int> result;
    auto reachable = graph.ReachableWithin(from, maxMinutes);
    std::unordered_set<std::string> nodeSet(reachable.begin(), reachable.end());
    for (const auto& r : restaurants) {
        if (nodeSet.count(r.district)) result.push_back(r.id);
    }
    return result;
}

RoutePlan RouteService::OneDayTour(const ds::Graph& graph,
                                    const std::vector<Restaurant>& restaurants,
                                    const std::string& start,
                                    const std::vector<std::string>& requiredCategories) const {
    RoutePlan plan;
    if (requiredCategories.empty()) return plan;

    // ============ 贪心集合覆盖（基于 Dijkstra） ============
    // 目标：从起点商圈出发，按最短路径顺序访问覆盖所有必吃类别的商圈。
    //
    // 算法：
    //   1. 从当前节点开始
    //   2. 对每个尚未覆盖的类别，用 Dijkstra 找到当前节点到该类别中
    //      最近餐厅所在商圈的最短路径
    //   3. 选择最近的那个类别，标记为已覆盖，移动到该商圈
    //   4. 重复 2-3 直到所有类别均已覆盖或无可用的商圈
    //
    // 这是带约束的最小路径覆盖问题的贪心近似，耗时 = 各段 Dijkstra 之和。
    // ==========================================================
    std::string current = start;
    std::unordered_set<std::string> visitedNodes;
    std::unordered_set<std::string> coveredCategories;
    plan.pathNodes.push_back(current);
    visitedNodes.insert(current);

    for (const auto& cat : requiredCategories) {
        if (coveredCategories.count(cat)) continue;

        // Dijkstra：找到包含该类别餐厅的最近商圈
        int bestMinutes = std::numeric_limits<int>::max();
        std::string bestNode;
        std::vector<std::string> bestPath;

        for (const auto& r : restaurants) {
            if (r.district.empty() || visitedNodes.count(r.district)) continue;
            if (r.category != cat) continue;
            auto res = graph.ShortestPath(current, r.district);
            if (!res.reachable) continue;
            if (res.minutes < bestMinutes) {
                bestMinutes = res.minutes;
                bestNode = r.district;
                bestPath = res.path;
            }
        }

        if (bestNode.empty()) {
            // 尝试任意包含该类别餐厅的商圈（即使是已访问过的）
            for (const auto& r : restaurants) {
                if (r.district.empty() || r.category != cat) continue;
                auto res = graph.ShortestPath(current, r.district);
                if (!res.reachable) continue;
                if (res.minutes < bestMinutes) {
                    bestMinutes = res.minutes;
                    bestNode = r.district;
                    bestPath = res.path;
                }
            }
        }

        if (bestNode.empty()) continue; // 该类别的餐厅不可达

        // 追加路径节点（第一个是当前节点，跳过）
        for (size_t i = 1; i < bestPath.size(); ++i) {
            if (!visitedNodes.count(bestPath[i])) {
                plan.pathNodes.push_back(bestPath[i]);
                visitedNodes.insert(bestPath[i]);
            }
        }
        plan.minutes += bestMinutes;
        current = bestNode;
        coveredCategories.insert(cat);
    }

    plan.reachable = !coveredCategories.empty();

    std::unordered_set<std::string> nodeSet(plan.pathNodes.begin(), plan.pathNodes.end());
    for (const auto& r : restaurants) {
        if (nodeSet.count(r.district)) plan.restaurantIds.push_back(r.id);
    }
    return plan;
}

RouteService& GetRoute() {
    static RouteService instance;
    return instance;
}

} // namespace services
