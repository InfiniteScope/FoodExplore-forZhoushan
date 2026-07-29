// FoodExplorer - 收藏夹服务实现

#include "services/favorites_service.h"
#include "services/data_service.h"
#include <fstream>
#include <string>

namespace services {

static std::string Trim(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

void FavoritesService::Load(const std::vector<Restaurant>& all) {
    list_.Clear();
    std::ifstream fin("data/favorites.txt");
    if (!fin.is_open()) return;

    // 构建有效 id 集合
    std::vector<bool> valid(1000, false);
    for (const auto& r : all) valid[r.id] = true;

    std::string line;
    while (std::getline(fin, line)) {
        line = Trim(line);
        if (line.empty() || line[0] == '#') continue;
        int id = std::atoi(line.c_str());
        if (id > 0 && id < (int)valid.size() && valid[id] && !Contains(id)) {
            list_.PushBack(id);
        }
    }
}

void FavoritesService::Save() const {
    std::ofstream fout("data/favorites.txt");
    if (!fout.is_open()) return;
    fout << "# FoodExplorer - 收藏的餐厅 id（每行一个）\n";
    list_.ForEach([&fout](int id) { fout << id << "\n"; });
}

void FavoritesService::Add(int restaurantId) {
    if (!Contains(restaurantId)) list_.PushBack(restaurantId);
}

bool FavoritesService::Remove(int restaurantId) {
    return list_.Remove([restaurantId](int id) { return id == restaurantId; });
}

void FavoritesService::Clear() {
    list_.Clear();
}

bool FavoritesService::Contains(int restaurantId) const {
    bool found = false;
    list_.ForEach([&found, restaurantId](int id) {
        if (id == restaurantId) found = true;
    });
    return found;
}

std::vector<int> FavoritesService::List() const {
    std::vector<int> result;
    result.reserve(list_.Size());
    list_.ForEach([&result](int id) { result.push_back(id); });
    return result;
}

std::vector<int> FavoritesService::ListReverse() const {
    std::vector<int> result;
    result.reserve(list_.Size());
    list_.ForEachReverse([&result](int id) { result.push_back(id); });
    return result;
}

FavoritesService& GetFavorites() {
    static FavoritesService instance;
    return instance;
}

} // namespace services
