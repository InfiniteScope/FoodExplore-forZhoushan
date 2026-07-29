// FoodExplorer - 餐厅数据加载器
// 解析 R|D| 管道分隔格式的 food.txt

#include "models/restaurant.h"
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <unordered_map>

static std::string Trim(const std::string &s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

// 按 '|' 分割，返回给定下标（从0开始）的字段
static std::string FieldAt(const std::string &line, int idx) {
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

std::vector<Restaurant> LoadRestaurants(const char *filename) {
    std::vector<Restaurant> result;
    std::ifstream fin(filename);
    if (!fin.is_open()) return result;

    std::string line;
    Restaurant current;
    bool hasCurrent = false;

    while (std::getline(fin, line)) {
        line = Trim(line);
        if (line.empty() || line[0] == '#') continue;

        if (line[0] == 'R' && line.size() > 2 && line[1] == '|') {
            if (hasCurrent) result.push_back(std::move(current));
            current = Restaurant{};

            current.id       = std::atoi(FieldAt(line, 1).c_str());
            current.name      = FieldAt(line, 2);
            current.rating    = (float)std::atof(FieldAt(line, 3).c_str());
            current.avgCost   = (float)std::atof(FieldAt(line, 4).c_str());
            current.minCost   = (float)std::atof(FieldAt(line, 5).c_str());
            current.lat       = std::atof(FieldAt(line, 6).c_str());
            current.lng       = std::atof(FieldAt(line, 7).c_str());
            current.category  = FieldAt(line, 8);
            current.photoPath = FieldAt(line, 9);

            hasCurrent = true;
        } else if (line[0] == 'D' && line.size() > 2 && line[1] == '|') {
            Dish d;
            d.name    = FieldAt(line, 2);
            d.flavor  = FieldAt(line, 3);
            d.rating  = (float)std::atof(FieldAt(line, 4).c_str());
            d.price   = (float)std::atof(FieldAt(line, 5).c_str());
            current.dishes.push_back(std::move(d));
        }
    }

    if (hasCurrent) result.push_back(std::move(current));
    return result;
}

void LoadDistricts(const char *filename, std::vector<Restaurant>& restaurants) {
    std::ifstream fin(filename);
    if (!fin.is_open()) return;

    std::unordered_map<int, std::string> districtMap;
    std::string line;
    while (std::getline(fin, line)) {
        line = Trim(line);
        if (line.empty() || line[0] == '#') continue;
        int id = std::atoi(FieldAt(line, 0).c_str());
        std::string district = FieldAt(line, 1);
        if (id > 0 && !district.empty()) districtMap[id] = district;
    }

    for (auto& r : restaurants) {
        auto it = districtMap.find(r.id);
        if (it != districtMap.end()) r.district = it->second;
    }
}

Spiciness GetSpiciness(const Restaurant& r) {
    Spiciness maxSpicy = Spiciness::None;
    for (const auto& d : r.dishes) {
        if (d.flavor.find("麻辣") != std::string::npos) {
            return Spiciness::Hot;
        }
        if (d.flavor.find("香辣") != std::string::npos ||
            d.flavor.find("油辣") != std::string::npos) {
            if (maxSpicy < Spiciness::Mild) maxSpicy = Spiciness::Mild;
        }
    }
    return maxSpicy;
}

bool IsSweet(const Restaurant& r) {
    for (const auto& d : r.dishes) {
        if (d.flavor.find("甜") != std::string::npos) return true;
    }
    return false;
}

bool IsSeafood(const Restaurant& r) {
    return r.category.find("海鲜") != std::string::npos ||
           r.name.find("海鲜") != std::string::npos;
}

float GetCostPerformance(const Restaurant& r) {
    if (r.avgCost <= 0.0f) return 0.0f;
    return r.rating / r.avgCost;
}
