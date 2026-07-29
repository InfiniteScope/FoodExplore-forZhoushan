// FoodExplorer - 排行服务实现（基于堆的 Top-K）

#include "services/ranking_service.h"
#include "ds/heap.h"
#include <queue>
#include <functional>
#include <algorithm>
#include <string>

namespace services {

std::vector<RankedItem> RankingService::TopK(const std::vector<Restaurant>& restaurants,
                                             RankingMode mode, int k) const {
    if (k <= 0) return {};

    // ============ Top-K 算法（基于最小堆） ============
    // 目标：从 N 个候选中选出评分/性价比最高的 K 个。
    // 核心思想：维护一个大小为 K 的最小堆（堆顶是 K 个中"最差的"）。
    //   1. 前 K 个元素直接入堆
    //   2. 之后每个元素与堆顶比较：
    //      若新元素分数 > 堆顶分数（最小值），则弹出堆顶，加入新元素
    //   3. 最终堆中保留的就是最大的 K 个元素
    // 时间复杂度: O(N log K)
    // 空间复杂度: O(K)
    // 最终弹出后 reverse 得到降序排列
    // ================================================
    auto cmp = [](const RankedItem& a, const RankedItem& b) { return a.score > b.score; };
    ds::Heap<RankedItem, decltype(cmp)> heap(cmp);

    for (const auto& r : restaurants) {
        RankedItem item;
        item.id = r.id;
        if (mode == RankingMode::Popularity) {
            item.score = r.rating;
            item.label = "评分 " + std::to_string((int)(r.rating * 10) / 10.0f).substr(0, 3);
        } else {
            item.score = GetCostPerformance(r);
            item.label = "性价比 " + std::to_string((int)(item.score * 1000)).substr(0, 4);
        }

        if ((int)heap.Size() < k) {
            heap.Push(item);
        } else if (item.score > heap.Top().score) {
            heap.Pop();
            heap.Push(item);
        }
    }

    // 堆顶是最小值，依次弹出后 reverse 得到降序
    std::vector<RankedItem> result;
    result.reserve(heap.Size());
    while (!heap.Empty()) result.push_back(heap.Pop());
    std::reverse(result.begin(), result.end());
    return result;
}

RankingService& GetRanking() {
    static RankingService instance;
    return instance;
}

} // namespace services
