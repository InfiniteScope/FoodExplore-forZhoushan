// FoodExplorer - 图的实现（邻接表）

#include "ds/graph.h"
#include <algorithm>
#include <set>

namespace ds {

void Graph::AddNode(const std::string& name) {
    if (!HasNode(name)) {
        nodes_.push_back(name);
        adj_[name] = {};
    }
}

void Graph::AddEdge(const std::string& from, const std::string& to, int minutes) {
    AddNode(from);
    AddNode(to);
    adj_[from].push_back({to, minutes});
    adj_[to].push_back({from, minutes});
}

bool Graph::HasNode(const std::string& name) const {
    return adj_.find(name) != adj_.end();
}

Graph::PathResult Graph::ShortestPath(const std::string& from, const std::string& to) const {
    // ============ Dijkstra 最短路径算法 ============
    // 使用优先队列优化的经典 Dijkstra：
    //   1. 初始化所有节点距离为无穷大，起点距离为 0
    //   2. 每次从优先队列中取出距离最小的节点 u
    //   3. 对 u 的每条邻边 (u→v, w)，若 dist[u] + w < dist[v]，则松弛更新
    //   4. 通过 prev 映射反向回溯得到完整路径
    // 时间复杂度: O((V+E) log V)
    // =================================================
    PathResult res;
    if (!HasNode(from) || !HasNode(to)) return res;

    std::unordered_map<std::string, int> dist;
    std::unordered_map<std::string, std::string> prev;
    for (const auto& n : nodes_) dist[n] = std::numeric_limits<int>::max();

    using P = std::pair<int, std::string>;
    std::priority_queue<P, std::vector<P>, std::greater<P>> pq;

    dist[from] = 0;
    pq.emplace(0, from);

    while (!pq.empty()) {
        auto [d, u] = pq.top(); pq.pop();
        if (d > dist[u]) continue; // 过时条目，跳过
        if (u == to) break;
        for (const auto& e : adj_.at(u)) {
            int nd = d + e.minutes;
            if (nd < dist[e.to]) {     // 松弛操作
                dist[e.to] = nd;
                prev[e.to] = u;
                pq.emplace(nd, e.to);
            }
        }
    }

    if (dist[to] == std::numeric_limits<int>::max()) return res;

    res.minutes = dist[to];
    res.reachable = true;
    // 从终点沿 prev 反向回溯到起点，再反转得到正向路径
    std::string cur = to;
    while (true) {
        res.path.push_back(cur);
        if (cur == from) break;
        auto it = prev.find(cur);
        if (it == prev.end()) { res.reachable = false; break; }
        cur = it->second;
    }
    std::reverse(res.path.begin(), res.path.end());
    return res;
}

std::vector<std::string> Graph::ReachableWithin(const std::string& from, int maxMinutes) const {
    // ============ BFS 限时可达性搜索 ============
    // 使用队列进行广度优先搜索，但：
    //   1. 每条边的权重是时间（分钟），BFS 记录实际累计距离
    //   2. 当累计距离超过 maxMinutes 时停止该分支扩展
    //   3. 每次松弛时用 dist 数组确保找到的是最短路径
    // 注意：由于边权不同，这不是严格的层序遍历，而是 Dijkstra 的变种——用普通队列 + 限时剪枝
    // ==============================================
    std::vector<std::string> result;
    if (!HasNode(from)) return result;

    std::unordered_map<std::string, int> dist;
    for (const auto& n : nodes_) dist[n] = std::numeric_limits<int>::max();

    std::queue<std::pair<std::string, int>> q;
    q.emplace(from, 0);
    dist[from] = 0;

    while (!q.empty()) {
        auto [u, d] = q.front(); q.pop();
        if (d > maxMinutes) continue;  // 超出时间限制，跳过
        result.push_back(u);
        for (const auto& e : adj_.at(u)) {
            int nd = d + e.minutes;
            if (nd < dist[e.to] && nd <= maxMinutes) {
                dist[e.to] = nd;
                q.emplace(e.to, nd);
            }
        }
    }

    std::sort(result.begin(), result.end());
    result.erase(std::unique(result.begin(), result.end()), result.end());
    return result;
}

const std::vector<GraphEdge>& Graph::Neighbors(const std::string& name) const {
    static const std::vector<GraphEdge> empty;
    auto it = adj_.find(name);
    if (it == adj_.end()) return empty;
    return it->second;
}

} // namespace ds
