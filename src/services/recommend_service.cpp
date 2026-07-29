// FoodExplorer - 推荐服务实现

#include "services/recommend_service.h"
#include "services/data_service.h"
#include "ds/heap.h"
#include <cmath>
#include <unordered_map>
#include <unordered_set>
#include <algorithm>

namespace services {

// ============ 4维餐厅特征向量构建 ============
// 维度说明:
//   [0] 辣度：不辣=0, 微辣=0.33, 中辣=0.66, 重辣=1.0
//   [1] 甜度：含甜=1.0, 不含=0.0
//   [2] 价格敏感度：100 / 人均消费（越小越敏感），上限 1.0
//   [3] 海鲜偏好：是海鲜=1.0, 不是=0.0
// ================================================
static void RestaurantVector(const Restaurant& r, float out[4]) {
    Spiciness s = GetSpiciness(r);
    out[0] = (s == Spiciness::None) ? 0.0f :
             (s == Spiciness::Mild) ? 0.33f :
             (s == Spiciness::Medium) ? 0.66f : 1.0f;
    out[1] = IsSweet(r) ? 1.0f : 0.0f;
    out[2] = (r.avgCost > 0.0f) ? std::min(1.0f, 100.0f / r.avgCost) : 0.0f; // 越便宜值越高
    out[3] = IsSeafood(r) ? 1.0f : 0.0f;
}

// ============ 余弦相似度 ============
// cos(θ) = (A·B) / (|A| × |B|)
// 其中：
//   A·B = Σ(a[i] × b[i])       点积
//   |A| = sqrt(Σ a[i]²)          向量模长
// 返回值范围 [-1, 1]，值越大表示两向量方向越接近
// ====================================
static float CosineSimilaritySized(const float* a, const float* b, std::size_t n) {
    float dot = 0.0f, na = 0.0f, nb = 0.0f;
    for (std::size_t i = 0; i < n; ++i) {
        dot += a[i] * b[i];
        na += a[i] * a[i];
        nb += b[i] * b[i];
    }
    if (na <= 0.0f || nb <= 0.0f) return 0.0f;
    return dot / (std::sqrt(na) * std::sqrt(nb));
}

float RecommendService::CosineSimilarity(const float a[4], const float b[4]) const {
    return CosineSimilaritySized(a, b, 4);
}

UserProfile RecommendService::BuildProfile(bool likesSpicy, bool likesSweet,
                                            bool priceSensitive, bool likesSeafood) const {
    UserProfile p;
    p.spicy = likesSpicy ? 0.8f : 0.2f;
    p.sweet = likesSweet ? 0.8f : 0.2f;
    p.priceSensitive = priceSensitive ? 0.8f : 0.2f;
    p.seafood = likesSeafood ? 0.8f : 0.2f;
    return p;
}

UserProfile RecommendService::BuildProfileFromFavorites(const std::vector<Restaurant>& restaurants,
                                                        const std::vector<int>& favoriteIds) const {
    UserProfile p;
    if (favoriteIds.empty()) {
        // 无收藏时返回中性默认值（不显示标签）
        p.spicy = 0.25f;
        p.sweet = 0.25f;
        p.priceSensitive = 0.25f;
        p.seafood = 0.25f;
        return p;
    }

    std::unordered_set<int> favSet(favoriteIds.begin(), favoriteIds.end());
    float spicy = 0.0f, sweet = 0.0f, price = 0.0f, seafood = 0.0f;
    int count = 0;
    for (const auto& r : restaurants) {
        if (!favSet.count(r.id)) continue;
        float v[4];
        RestaurantVector(r, v);
        spicy   += v[0];
        sweet   += v[1];
        price   += v[2];
        seafood += v[3];
        ++count;
    }
    if (count > 0) {
        p.spicy = spicy / count;
        p.sweet = sweet / count;
        p.priceSensitive = price / count;
        p.seafood = seafood / count;
    }
    return p;
}

std::vector<RecommendItem> RecommendService::ContentRecommend(const std::vector<Restaurant>& restaurants,
                                                               const UserProfile& profile,
                                                               int topK) const {
    float u[4] = {profile.spicy, profile.sweet, profile.priceSensitive, profile.seafood};

    auto cmp = [](const RecommendItem& a, const RecommendItem& b) { return a.score > b.score; };
    ds::Heap<RecommendItem, decltype(cmp)> heap(cmp);

    for (const auto& r : restaurants) {
        float v[4];
        RestaurantVector(r, v);
        float sim = CosineSimilarity(u, v);

        RecommendItem item;
        item.id = r.id;
        item.score = sim;
        char buf[64];
        std::snprintf(buf, sizeof(buf), "相似度 %.2f", sim);
        item.reason = buf;

        if ((int)heap.Size() < topK) {
            heap.Push(item);
        } else if (item.score > heap.Top().score) {
            heap.Pop();
            heap.Push(item);
        }
    }

    std::vector<RecommendItem> result;
    result.reserve(heap.Size());
    while (!heap.Empty()) result.push_back(heap.Pop());
    std::reverse(result.begin(), result.end());
    return result;
}

// ============ 协同过滤推荐算法 ============
// 流程：
//   1. 将用户收藏的餐厅映射为全量餐厅空间中值为 4.5 的评分向量
//   2. 将每位美食家的评分同样映射到同一空间
//   3. 用余弦相似度计算用户与每位美食家的相似度
//   4. 找到最相似（sim 最大）的美食家
//   5. 推荐该美食家高分但用户尚未收藏的餐厅
// 缺点：冷启动需要用户先收藏餐厅；美食家数据有限
// ============================================
std::vector<RecommendItem> RecommendService::CollaborativeRecommend(const std::vector<Restaurant>& restaurants,
                                                                      const std::vector<int>& userRatings,
                                                                      int topK) const {
    const auto& ratings = GetData().CriticRatings();
    std::vector<std::string> critics = GetData().Critics();
    if (critics.empty()) return {};

    std::unordered_set<int> userSet(userRatings.begin(), userRatings.end());

    // 收集所有被用户或美食家评分过的餐厅 id
    std::vector<int> allIds;
    for (const auto& r : restaurants) allIds.push_back(r.id);
    std::sort(allIds.begin(), allIds.end());

    auto makeVector = [&](const std::string& critic) {
        std::vector<float> vec(allIds.size(), 0.0f);
        for (const auto& cr : ratings) {
            if (cr.critic != critic) continue;
            auto it = std::lower_bound(allIds.begin(), allIds.end(), cr.restaurantId);
            if (it != allIds.end() && *it == cr.restaurantId) {
                vec[it - allIds.begin()] = cr.rating;
            }
        }
        return vec;
    };

    std::vector<float> userVec(allIds.size(), 0.0f);
    for (int id : userRatings) {
        auto it = std::lower_bound(allIds.begin(), allIds.end(), id);
        if (it != allIds.end() && *it == id) userVec[it - allIds.begin()] = 4.5f;
    }

    // 通过余弦相似度找到最相似的美食家（取前 5 名）
    struct CriticMatch { std::string name; float sim; };
    std::vector<CriticMatch> matches;
    for (const auto& c : critics) {
        auto cvec = makeVector(c);
        float sim = CosineSimilaritySized(userVec.data(), cvec.data(), allIds.size());
        if (sim > 0.01f) matches.push_back({c, sim});
    }
    std::sort(matches.begin(), matches.end(),
              [](const CriticMatch& a, const CriticMatch& b) { return a.sim > b.sim; });
    if (matches.size() > 5) matches.resize(5);
    if (matches.empty()) return {};

    // 收集各匹配达人的高分推荐，标注相似度
    std::vector<RecommendItem> candidates;
    for (const auto& cm : matches) {
        std::vector<RecommendItem> criticItems;
        for (const auto& cr : ratings) {
            if (cr.critic != cm.name) continue;
            if (userSet.count(cr.restaurantId)) continue;
            RecommendItem item;
            item.id = cr.restaurantId;
            item.score = cr.rating / 5.0f * (0.5f + 0.5f * cm.sim);
            char buf[64];
            std::snprintf(buf, sizeof(buf), "%s 评分 %.1f | 与你相似度 %.0f%%", cm.name.c_str(), cr.rating, cm.sim * 100.0f);
            item.reason = buf;
            criticItems.push_back(item);
        }
        std::sort(criticItems.begin(), criticItems.end(),
                  [](const RecommendItem& a, const RecommendItem& b) { return a.score > b.score; });
        if (criticItems.size() > 3) criticItems.resize(3);
        candidates.insert(candidates.end(), criticItems.begin(), criticItems.end());
    }

    std::sort(candidates.begin(), candidates.end(),
              [](const RecommendItem& a, const RecommendItem& b) { return a.score > b.score; });

    if ((int)candidates.size() > topK) candidates.resize(topK);
    return candidates;
}

RecommendService& GetRecommend() {
    static RecommendService instance;
    return instance;
}

} // namespace services
