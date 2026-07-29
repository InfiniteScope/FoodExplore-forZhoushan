// FoodExplorer - 排行榜服务，基于自定义二叉堆
// 支持按评分（人气）和性价比排行的 Top-K 查询

#pragma once
#include "models/restaurant.h"
#include <string>
#include <vector>

namespace services {

enum class RankingMode {
    Popularity,      // 最高评分
    CostPerformance  // 最高性价比（评分/人均）
};

struct RankedItem {
    int id = 0;
    float score = 0.0f;
    std::string label;
};

class RankingService {
public:
    std::vector<RankedItem> TopK(const std::vector<Restaurant>& restaurants,
                                 RankingMode mode, int k) const;
};

RankingService& GetRanking();

} // namespace services
