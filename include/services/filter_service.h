// FoodExplorer - 多条件筛选服务（决策树逻辑）
// 根据预算、辣度、商圈分阶段筛选餐厅

#pragma once
#include "models/restaurant.h"
#include <string>
#include <vector>

namespace services {

struct FilterCriteria {
    float maxBudget = -1.0f;          // -1 表示无限制
    Spiciness maxSpiciness = Spiciness::Hot; // 允许的最高辣度
    std::string district;             // 空串表示不限商圈
    std::string tag;                  // 空串表示不限分类标签
};

class FilterService {
public:
    std::vector<int> Apply(const std::vector<Restaurant>& restaurants,
                           const FilterCriteria& criteria) const;

    // 决策树分步执行：返回每一步筛选后的结果
    std::vector<int> ApplyStep(const std::vector<Restaurant>& restaurants,
                                const FilterCriteria& criteria,
                                int step) const;
};

FilterService& GetFilter();

} // namespace services
