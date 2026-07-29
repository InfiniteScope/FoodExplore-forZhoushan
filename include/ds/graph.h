// FoodExplorer - 无向加权图（邻接表实现）
// 用于商圈路网：Dijkstra 最短路径 & BFS 限时可达性查询

#pragma once
#include <string>
#include <vector>
#include <unordered_map>
#include <limits>
#include <queue>
#include <functional>

namespace ds {

struct GraphEdge {
    std::string to;
    int minutes = 0;
};

class Graph {
public:
    void AddNode(const std::string& name);
    void AddEdge(const std::string& from, const std::string& to, int minutes);

    bool HasNode(const std::string& name) const;
    const std::vector<std::string>& Nodes() const { return nodes_; }

    // Dijkstra 最短路径：返回总耗时（分钟）和路径节点列表；不可达时 path 为空
    struct PathResult {
        int minutes = std::numeric_limits<int>::max();
        std::vector<std::string> path;
        bool reachable = false;
    };
    PathResult ShortestPath(const std::string& from, const std::string& to) const;

    // BFS 限时搜索：返回 maxMinutes 分钟内可达的所有节点（含起点）
    std::vector<std::string> ReachableWithin(const std::string& from, int maxMinutes) const;

    // 获取某节点的直接邻居
    const std::vector<GraphEdge>& Neighbors(const std::string& name) const;

private:
    std::vector<std::string> nodes_;
    std::unordered_map<std::string, std::vector<GraphEdge>> adj_;
};

} // namespace ds
