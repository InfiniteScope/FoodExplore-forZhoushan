// FoodExplorer - 基于动态数组实现的二叉堆
// 用于 Top-K 排行服务，通过 Comparator 支持最大堆和最小堆
// 
// 二叉堆是一个完全二叉树，用数组存储：
//   节点 i 的左子节点 = 2i+1，右子节点 = 2i+2，父节点 = (i-1)/2
//
// 核心操作：
//   SiftUp:   新元素插入末尾后，逐层与父节点比较并交换，直到满足堆性质。
//             时间复杂度 O(log N)
//   SiftDown: 弹出堆顶后，将末尾元素移到堆顶，逐层与较优子节点交换。
//             时间复杂度 O(log N)
//   Heapify:  从最后一个非叶节点开始，自底向上对每个节点做 SiftDown。
//             时间复杂度 O(N)（Floyd 建堆法）

#pragma once
#include <cstddef>
#include <vector>
#include <functional>
#include <stdexcept>

namespace ds {

template <typename T, typename Compare = std::less<T>>
class Heap {
public:
    Heap() = default;
    explicit Heap(const Compare& cmp) : cmp_(cmp) {}
    explicit Heap(const std::vector<T>& items) : data_(items) { Heapify(); }
    explicit Heap(std::vector<T>&& items) : data_(std::move(items)) { Heapify(); }
    Heap(const std::vector<T>& items, const Compare& cmp) : data_(items), cmp_(cmp) { Heapify(); }

    // 插入元素 放到数组末尾，然后上浮到正确位置
    void Push(const T& value) {
        data_.push_back(value);
        SiftUp(data_.size() - 1);
    }
    void Push(T&& value) {
        data_.push_back(std::move(value));
        SiftUp(data_.size() - 1);
    }

    // 弹出堆顶 将末尾元素移到堆顶，然后下沉
    T Pop() {
        if (data_.empty()) throw std::runtime_error("堆为空");
        T top = std::move(data_[0]);
        data_[0] = std::move(data_.back());
        data_.pop_back();
        if (!data_.empty()) SiftDown(0);
        return top;
    }

    const T& Top() const {
        if (data_.empty()) throw std::runtime_error("堆为空");
        return data_[0];
    }

    bool Empty() const { return data_.empty(); }
    std::size_t Size() const { return data_.size(); }
    void Clear() { data_.clear(); }

    // 通过反复 Pop 保留堆顶方向的前 K 个元素
    // 例如：最小堆的 Top 是最小值，保留前 K 个 → 只保留最小的 K 个
    void KeepTopK(std::size_t k) {
        while (data_.size() > k) Pop();
    }

    const std::vector<T>& Raw() const { return data_; }

private:
    // Floyd 建堆：从最后一个非叶节点 (n/2-1) 开始，对每个节点 SiftDown
    // 时间复杂度 O(N)
    void Heapify() {
        if (data_.empty()) return;
        for (int i = (int)data_.size() / 2 - 1; i >= 0; --i) SiftDown((std::size_t)i);
    }

    // 上浮：与父节点比较，若优于父节点则交换，直到满足堆性质
    void SiftUp(std::size_t idx) {
        while (idx > 0) {
            std::size_t parent = (idx - 1) / 2;
            if (!cmp_(data_[idx], data_[parent])) break;
            std::swap(data_[idx], data_[parent]);
            idx = parent;
        }
    }

    // 下沉：与两个子节点比较，与较优的那个交换，直到满足堆性质
    void SiftDown(std::size_t idx) {
        std::size_t n = data_.size();
        while (true) {
            std::size_t left = idx * 2 + 1;
            std::size_t right = idx * 2 + 2;
            std::size_t best = idx;
            if (left < n && cmp_(data_[left], data_[best])) best = left;
            if (right < n && cmp_(data_[right], data_[best])) best = right;
            if (best == idx) break;
            std::swap(data_[idx], data_[best]);
            idx = best;
        }
    }

    std::vector<T> data_;
    Compare cmp_;
};

} // namespace ds
