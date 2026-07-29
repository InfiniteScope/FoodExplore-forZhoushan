// FoodExplorer - 搜索与综合排序服务实现
// 按距离、性价比、评分加权排序，同时被搜索和智能推荐复用。

#include "services/search_rank_service.h"
#include "ds/heap.h"
#include <cmath>
#include <algorithm>
#include <cctype>
#include <cstdio>

namespace services {

// 地球半径（千米）
static constexpr double kEarthRadiusKm = 6371.0;
static constexpr double kPi = 3.14159265358979323846;

static std::string ToLower(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    for (unsigned char c : s) out.push_back(static_cast<char>(std::tolower(c)));
    return out;
}

static bool ContainsIgnoreCase(const std::string& text, const std::string& query) {
    if (query.empty()) return true;
    std::string t = ToLower(text);
    std::string q = ToLower(query);
    return t.find(q) != std::string::npos;
}

double SearchRankService::HaversineKm(double lat1, double lng1, double lat2, double lng2) {
    double phi1 = lat1 * kPi / 180.0;
    double phi2 = lat2 * kPi / 180.0;
    double dphi = (lat2 - lat1) * kPi / 180.0;
    double dlambda = (lng2 - lng1) * kPi / 180.0;
    double a = std::sin(dphi / 2.0) * std::sin(dphi / 2.0)
             + std::cos(phi1) * std::cos(phi2)
             * std::sin(dlambda / 2.0) * std::sin(dlambda / 2.0);
    double c = 2.0 * std::atan2(std::sqrt(a), std::sqrt(1.0 - a));  
    return kEarthRadiusKm * c;
}

float SearchRankService::NormalizeValue(const Restaurant& r) {
    // 性价比 = 评分 / 人均，再压缩到 [0,1]
    float cp = GetCostPerformance(r);
    // 经验：cp > 0.2 认为很好，线性缩放
    return std::min(1.0f, cp / 0.2f);
}

float SearchRankService::ComputeScore(const Restaurant& r, double userLat, double userLng,
                                      float wDistance, float wValue, float wRating) {
    // 不同指标的权值可改
    float distanceScore = 0.0f;
    if (userLat != 0.0 || userLng != 0.0) {
        double distKm = HaversineKm(userLat, userLng, r.lat, r.lng);
        // 距离分：1km 内接近 1，越远衰减
        distanceScore = static_cast<float>(1.0 / (1.0 + distKm));
    }
    float valueScore = NormalizeValue(r);
    float ratingScore = r.rating / 5.0f;

    float totalWeight = wDistance + wValue + wRating;
    if (totalWeight <= 0.0f) totalWeight = 1.0f;

    return (wDistance * distanceScore + wValue * valueScore + wRating * ratingScore) / totalWeight;
}

bool SearchRankService::MatchesKeyword(const Restaurant& r, const std::string& keyword) {
    if (keyword.empty()) return true;
    if (ContainsIgnoreCase(r.name, keyword)) return true;
    if (ContainsIgnoreCase(r.category, keyword)) return true;
    for (const auto& d : r.dishes) {
        if (ContainsIgnoreCase(d.name, keyword)) return true;
        if (ContainsIgnoreCase(d.flavor, keyword)) return true;
    }
    return false;
}

std::vector<SearchResultItem> SearchRankService::Search(const std::vector<Restaurant>& restaurants,
                                                         const std::string& keyword,
                                                         double userLat, double userLng,
                                                         int topK,
                                                         float wDistance,
                                                         float wValue,
                                                         float wRating) const {
    if (topK <= 0) return {};

    std::vector<const Restaurant*> matched;
    matched.reserve(restaurants.size());
    for (const auto& r : restaurants) {
        if (MatchesKeyword(r, keyword)) matched.push_back(&r);
    }

    return Rank(matched, userLat, userLng, topK, wDistance, wValue, wRating);
}

std::vector<SearchResultItem> SearchRankService::Rank(const std::vector<Restaurant>& candidates,
                                                       double userLat, double userLng,
                                                       int topK,
                                                       float wDistance,
                                                       float wValue,
                                                       float wRating) const {
    std::vector<const Restaurant*> ptrs;
    ptrs.reserve(candidates.size());
    for (const auto& r : candidates) ptrs.push_back(&r);
    return Rank(ptrs, userLat, userLng, topK, wDistance, wValue, wRating);
}

std::vector<SearchResultItem> SearchRankService::Rank(const std::vector<const Restaurant*>& candidates,
                                                               double userLat, double userLng,
                                                               int topK,
                                                               float wDistance,
                                                               float wValue,
                                                               float wRating) const {
    if (topK <= 0) return {};

    auto cmp = [](const SearchResultItem& a, const SearchResultItem& b) { return a.score > b.score; };
    ds::Heap<SearchResultItem, decltype(cmp)> heap(cmp);

    for (const Restaurant* rptr : candidates) {
        if (!rptr) continue;
        const Restaurant& r = *rptr;
        SearchResultItem item;
        item.id = r.id;
        item.distanceKm = (userLat != 0.0 || userLng != 0.0)
                        ? static_cast<float>(HaversineKm(userLat, userLng, r.lat, r.lng))
                        : 0.0f;
        item.score = ComputeScore(r, userLat, userLng, wDistance, wValue, wRating);

        char buf[128];
        std::snprintf(buf, sizeof(buf), "评分 %.1f · %.1fkm", r.rating, item.distanceKm);
        item.reason = buf;

        if ((int)heap.Size() < topK) {
            heap.Push(item);
        } else if (item.score > heap.Top().score) {
            heap.Pop();
            heap.Push(item);
        }
    }

    std::vector<SearchResultItem> result;
    result.reserve(heap.Size());
    while (!heap.Empty()) result.push_back(heap.Pop());
    std::reverse(result.begin(), result.end());
    return result;
}

SearchRankService& GetSearchRank() {
    static SearchRankService instance;
    return instance;
}

} // namespace services
