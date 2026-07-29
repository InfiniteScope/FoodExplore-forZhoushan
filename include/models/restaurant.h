// FoodExplorer - 餐厅和菜品数据模型 + food.txt 解析器
// 格式: R|id|店名|评分|人均|最低消费|纬度|经度|分类
//       D|餐厅id|菜品名|口味|评分|价格

#pragma once
#include <string>
#include <vector>

struct Dish {
    std::string name;
    std::string flavor;   // 口味，如 "咸鲜" "麻辣" "清淡"
    float rating = 0.0f;
    float price  = 0.0f;
};

struct Restaurant {
    int         id       = 0;
    std::string name;
    float       rating   = 0.0f;   // 评分 1.0 - 5.0
    float       avgCost  = 0.0f;   // 人均消费
    float       minCost  = 0.0f;
    double      lat      = 0.0;
    double      lng      = 0.0;
    std::string category;          // 分类，如 "海鲜排档"
    std::string district;          // 商圈，如 "定海区"
    std::string photoPath;         // 本地缓存的店面照片路径
    std::vector<Dish> dishes;
};

// 根据菜品口味推导辣度等级
enum class Spiciness {
    None = 0,   // 不辣
    Mild,       // 微辣（香辣/油辣）
    Medium,     // 中辣
    Hot         // 重辣（麻辣）
};

// 从 food.txt 加载餐厅数据，加载失败返回空向量
std::vector<Restaurant> LoadRestaurants(const char *filename);

// 从 districts.txt 加载 id->商圈映射并填充 Restaurant::district
void LoadDistricts(const char *filename, std::vector<Restaurant>& restaurants);

// 推荐/筛选辅助函数
Spiciness GetSpiciness(const Restaurant& r);
bool IsSweet(const Restaurant& r);
bool IsSeafood(const Restaurant& r);
float GetCostPerformance(const Restaurant& r); // 评分 / 人均消费
