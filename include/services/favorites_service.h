// FoodExplorer - 收藏夹服务，基于自定义双向链表
// 提供添加/移除/清空操作，支持持久化到 favorites.txt

#pragma once
#include "models/restaurant.h"
#include "ds/linked_list.h"
#include <vector>

namespace services {

class FavoritesService {
public:
    void Load(const std::vector<Restaurant>& all);
    void Save() const;

    void Add(int restaurantId);
    bool Remove(int restaurantId);
    void Clear();
    bool Contains(int restaurantId) const;

    std::vector<int> List() const;        // 正序
    std::vector<int> ListReverse() const; // 反序
    std::size_t Size() const { return list_.Size(); }

private:
    ds::DoublyLinkedList<int> list_;
};

FavoritesService& GetFavorites();

} // namespace services
