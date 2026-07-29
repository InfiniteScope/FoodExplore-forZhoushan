// FoodExplorer - 中心数据服务
// 加载餐厅、商圈、路网和美食家评分数据，维护内存标签哈希索引

#pragma once
#include "models/restaurant.h"
#include "ds/graph.h"
#include "ds/hash_table.h"
#include <string>
#include <vector>
#include <unordered_map>

namespace services {

struct CriticRating {
    std::string critic;
    int restaurantId = 0;
    float rating = 0.0f;
};

class DataService {
public:
    bool LoadAll();

    const std::vector<Restaurant>& Restaurants() const { return restaurants_; }
    const ds::Graph& RoadGraph() const { return graph_; }
    const ds::HashTable<std::string, std::vector<int>>& TagIndex() const { return tagIndex_; }
    const std::vector<std::string>& Districts() const { return districts_; }

    const Restaurant* FindRestaurant(int id) const;
    std::vector<std::string> AllTags() const;
    std::vector<std::string> AllDistricts() const { return districts_; }

    const std::vector<CriticRating>& CriticRatings() const { return criticRatings_; }
    std::vector<std::string> Critics() const;

private:
    std::vector<Restaurant> restaurants_;
    ds::Graph graph_;
    ds::HashTable<std::string, std::vector<int>> tagIndex_;
    std::vector<std::string> districts_;
    std::vector<CriticRating> criticRatings_;
};

// 全局单例访问器
DataService& GetData();

} // namespace services
