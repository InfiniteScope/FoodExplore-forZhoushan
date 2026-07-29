// FoodExplorer - 搜索与综合排序服务
// 支持按店名、菜品名搜索，并按距离/性价比/评分加权排序。
// 该排序算法也被路径页面的智能推荐复用。

#pragma once
#include "models/restaurant.h"
#include <string>
#include <vector>

namespace services {

struct SearchResultItem {
    int id = 0;
    float score = 0.0f;      // 加权综合分
    float distanceKm = 0.0f; // 与用户位置的直线距离
    std::string reason;      // 简短说明，如 "评分 4.5 · 1.2km"
};

class SearchRankService {
public:
    // 设置默认权重：距离越近分越高，性价比越高分越高，评分越高分越高
    static constexpr float kDefaultDistanceWeight = 0.45f;
    static constexpr float kDefaultValueWeight    = 0.30f;
    static constexpr float kDefaultRatingWeight   = 0.25f;

    // 按关键词搜索餐厅（匹配店名或菜品名），返回按加权分排序的前 topK 个结果
    // userLat/userLng 为 0 时距离分失效，仅按性价比+评分排序
    std::vector<SearchResultItem> Search(const std::vector<Restaurant>& restaurants,
                                          const std::string& keyword,
                                          double userLat, double userLng,
                                          int topK = 20,
                                          float wDistance = kDefaultDistanceWeight,
                                          float wValue = kDefaultValueWeight,
                                          float wRating = kDefaultRatingWeight) const;

    // 对候选餐厅列表进行加权排序（用于智能推荐），返回前 topK 个
    std::vector<SearchResultItem> Rank(const std::vector<Restaurant>& candidates,
                                        double userLat, double userLng,
                                        int topK = 5,
                                        float wDistance = kDefaultDistanceWeight,
                                        float wValue = kDefaultValueWeight,
                                        float wRating = kDefaultRatingWeight) const;

    // 对候选餐厅指针列表进行加权排序（避免不必要的拷贝）
    std::vector<SearchResultItem> Rank(const std::vector<const Restaurant*>& candidates,
                                        double userLat, double userLng,
                                        int topK = 5,
                                        float wDistance = kDefaultDistanceWeight,
                                        float wValue = kDefaultValueWeight,
                                        float wRating = kDefaultRatingWeight) const;

private:
    // 计算两点直线距离（千米）
    static double HaversineKm(double lat1, double lng1, double lat2, double lng2);

    // 归一化性价比到 [0,1]
    static float NormalizeValue(const Restaurant& r);

    // 计算单个餐厅的综合分
    static float ComputeScore(const Restaurant& r, double userLat, double userLng,
                              float wDistance, float wValue, float wRating);

    // 判断餐厅是否匹配关键词
    static bool MatchesKeyword(const Restaurant& r, const std::string& keyword);
};

SearchRankService& GetSearchRank();

} // namespace services
