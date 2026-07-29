// FoodExplorer - 分离链接法哈希表
// 用于按分类/标签索引餐厅
//
// 解决哈希冲突的方式：每个桶（bucket）是一个链表（std::list）。
// 当多个 key 映射到同一个桶时，它们以链表形式存储在同一个桶中。
// 查找时先定位桶（O(1)），然后在链表内线性查找（O(m)，m 为链表长度）。
// 负载因子过高时性能下降，需要适当增大桶数或 rehash。
//
// 哈希函数：std::hash<K>{}(key) % bucket_count

#pragma once
#include <cstddef>
#include <functional>
#include <vector>
#include <list>
#include <utility>

namespace ds {

template <typename K, typename V>
class HashTable {
public:
    explicit HashTable(std::size_t bucketCount = 16) : buckets_(bucketCount) {}

    void Insert(const K& key, const V& value) {
        auto& bucket = buckets_[BucketIndex(key)];
        for (auto& p : bucket) {
            if (p.first == key) {
                p.second = value;
                return;
            }
        }
        bucket.emplace_back(key, value);
        ++size_;
    }

    V* Find(const K& key) {
        auto& bucket = buckets_[BucketIndex(key)];
        for (auto& p : bucket) {
            if (p.first == key) return &p.second;
        }
        return nullptr;
    }

    const V* Find(const K& key) const {
        const auto& bucket = buckets_[BucketIndex(key)];
        for (const auto& p : bucket) {
            if (p.first == key) return &p.second;
        }
        return nullptr;
    }

    bool Contains(const K& key) const {
        return Find(key) != nullptr;
    }

    // 从链表中删除：定位桶后沿链表查找并删除匹配节点
    void Remove(const K& key) {
        auto& bucket = buckets_[BucketIndex(key)];
        for (auto it = bucket.begin(); it != bucket.end(); ++it) {
            if (it->first == key) {
                bucket.erase(it);
                --size_;
                return;
            }
        }
    }

    std::size_t Size() const { return size_; }
    bool Empty() const { return size_ == 0; }

    template <typename Func>
    void ForEach(Func&& func) const {
        for (const auto& bucket : buckets_) {
            for (const auto& p : bucket) func(p.first, p.second);
        }
    }

private:
    std::size_t BucketIndex(const K& key) const {
        return std::hash<K>{}(key) % buckets_.size();
    }

    std::vector<std::list<std::pair<K, V>>> buckets_;
    std::size_t size_ = 0;
};

} // namespace ds
