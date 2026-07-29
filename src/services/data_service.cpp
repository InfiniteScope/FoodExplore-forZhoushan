// FoodExplorer - 数据服务实现

#include "services/data_service.h"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cstdio>
#include <set>

namespace services {

static std::string Trim(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

static std::string FieldAt(const std::string& line, int idx) {
    int cur = 0;
    size_t start = 0;
    for (size_t i = 0; i <= line.size(); ++i) {
        if (i == line.size() || line[i] == '|') {
            if (cur == idx) return line.substr(start, i - start);
            ++cur;
            start = i + 1;
        }
    }
    return "";
}

bool DataService::LoadAll() {
    restaurants_ = LoadRestaurants("data/food.txt");
    if (restaurants_.empty()) return false;
    LoadDistricts("data/districts.txt", restaurants_);

    // 从分类构建标签索引
    tagIndex_ = ds::HashTable<std::string, std::vector<int>>(32);
    for (const auto& r : restaurants_) {
        auto* list = tagIndex_.Find(r.category);
        if (list) {
            list->push_back(r.id);
        } else {
            tagIndex_.Insert(r.category, std::vector<int>{r.id});
        }
    }

    // 收集去重的商圈列表
    std::set<std::string> districtSet;
    for (const auto& r : restaurants_) {
        if (!r.district.empty()) districtSet.insert(r.district);
    }
    districts_.assign(districtSet.begin(), districtSet.end());

    // 加载路网
    std::ifstream roadFin("data/roads.txt");
    if (roadFin.is_open()) {
        std::string line;
        while (std::getline(roadFin, line)) {
            line = Trim(line);
            if (line.empty() || line[0] == '#') continue;
            std::string from = FieldAt(line, 0);
            std::string to = FieldAt(line, 1);
            int minutes = std::atoi(FieldAt(line, 2).c_str());
            if (!from.empty() && !to.empty() && minutes > 0) {
                graph_.AddEdge(from, to, minutes);
            }
        }
    }

    // 加载美食家评分
    std::ifstream criticFin("data/critics.txt");
    if (criticFin.is_open()) {
        std::string line;
        while (std::getline(criticFin, line)) {
            line = Trim(line);
            if (line.empty() || line[0] == '#') continue;
            CriticRating cr;
            cr.critic = FieldAt(line, 0);
            cr.restaurantId = std::atoi(FieldAt(line, 1).c_str());
            cr.rating = (float)std::atof(FieldAt(line, 2).c_str());
            if (!cr.critic.empty() && cr.restaurantId > 0) {
                criticRatings_.push_back(cr);
            }
        }
    }

    return true;
}

const Restaurant* DataService::FindRestaurant(int id) const {
    for (const auto& r : restaurants_) {
        if (r.id == id) return &r;
    }
    return nullptr;
}

std::vector<std::string> DataService::AllTags() const {
    std::vector<std::string> tags;
    tagIndex_.ForEach([&tags](const std::string& key, const std::vector<int>&) {
        tags.push_back(key);
    });
    std::sort(tags.begin(), tags.end());
    return tags;
}

std::vector<std::string> DataService::Critics() const {
    std::set<std::string> names;
    for (const auto& cr : criticRatings_) names.insert(cr.critic);
    return std::vector<std::string>(names.begin(), names.end());
}

DataService& GetData() {
    static DataService instance;
    return instance;
}

} // namespace services
