// FoodExplorer - 推荐服务
// 基于内容的余弦相似度推荐 + 基于美食家的协同过滤推荐

#pragma once
#include "models/restaurant.h"
#include <string>
#include <vector>

namespace services {

// 用户口味画像（4 维特征向量）
struct UserProfile {
    float spicy = 0.0f;         // 0~1 辣度接受度
    float sweet = 0.0f;         // 0~1 甜度偏好
    float priceSensitive = 0.0f; // 0~1 价格敏感度（越高越偏好低价）
    float seafood = 0.0f;       // 0~1 海鲜偏好
};

struct RecommendItem {
    int id = 0;
    float score = 0.0f;
    std::string reason;
};

class RecommendService {
public:
    // 基于内容：计算餐厅特征向量与用户画像的余弦相似度
    std::vector<RecommendItem> ContentRecommend(const std::vector<Restaurant>& restaurants,
                                                 const UserProfile& profile,
                                                 int topK) const;

    // 协同过滤：找到与用户评分最相似的美食家，推荐其高分但用户尚未收藏的餐厅
    std::vector<RecommendItem> CollaborativeRecommend(const std::vector<Restaurant>& restaurants,
                                                        const std::vector<int>& userRatings, // 用户已收藏的餐厅 id 列表
                                                        int topK) const;

    // 根据显式偏好构建用户画像
    UserProfile BuildProfile(bool likesSpicy, bool likesSweet, bool priceSensitive, bool likesSeafood) const;

    // 根据用户收藏的餐厅自动构建画像
    UserProfile BuildProfileFromFavorites(const std::vector<Restaurant>& restaurants,
                                           const std::vector<int>& favoriteIds) const;

private:
    float CosineSimilarity(const float a[4], const float b[4]) const;
};

RecommendService& GetRecommend();

} // namespace services
