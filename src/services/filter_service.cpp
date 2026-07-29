// FoodExplorer - 筛选服务实现

#include "services/filter_service.h"

namespace services {

std::vector<int> FilterService::Apply(const std::vector<Restaurant>& restaurants,
                                      const FilterCriteria& criteria) const {
    std::vector<int> result;
    for (const auto& r : restaurants) {
        if (criteria.maxBudget >= 0.0f && r.avgCost > criteria.maxBudget) continue;
        if (static_cast<int>(GetSpiciness(r)) > static_cast<int>(criteria.maxSpiciness)) continue;
        if (!criteria.district.empty() && r.district != criteria.district) continue;
        if (!criteria.tag.empty() && r.category != criteria.tag) continue;
        result.push_back(r.id);
    }
    return result;
}

std::vector<int> FilterService::ApplyStep(const std::vector<Restaurant>& restaurants,
                                          const FilterCriteria& criteria,
                                          int step) const {
    FilterCriteria c = criteria;
    switch (step) {
        case 0: // 仅按预算
            c.maxSpiciness = Spiciness::Hot;
            c.district.clear();
            c.tag.clear();
            break;
        case 1: // 预算 + 辣度
            c.district.clear();
            c.tag.clear();
            break;
        case 2: // 预算 + 辣度 + 商圈
            c.tag.clear();
            break;
        case 3: // 所有条件
        default:
            break;
    }
    return Apply(restaurants, c);
}

FilterService& GetFilter() {
    static FilterService instance;
    return instance;
}

} // namespace services
