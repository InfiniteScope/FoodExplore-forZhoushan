#!/usr/bin/env python3
"""
从高德 API 抓取舟山地区真实餐厅 POI 数据。
根据餐厅分类自动生成菜品/口味。
下载店面照片并缓存到本地。
按地理位置 + 评分均匀选取约250家餐厅。
"""

import json
import os
import urllib.request
import urllib.parse
import time
import random
import math
from pathlib import Path

# 高德 API 配置
BASE_URL = "https://restapi.amap.com/v3/place/text"

# 舟山城市编码
CITY = "330900"
CITY_NAME = "舟山"

# 舟山区县（adcode -> 名称）
DISTRICTS = {
    "330902": "定海区",
    "330903": "普陀区",
    "330921": "岱山县",
    "330922": "嵊泗县",
}

# 多关键词搜索以获取多样的餐厅覆盖
KEYWORDS = ["餐厅", "美食", "海鲜", "火锅", "川菜", "烧烤", "小吃", "面馆", "自助餐", "日料"]

# 输出文件
OUTPUT_FILE = Path("data/food.txt")
PHOTO_DIR = Path("data/photos")

# 目标餐厅数量
TARGET_COUNT = 250

# 分类 -> 菜品映射（根据真实分类自动生成）
CATEGORY_DISHES = {
    "海鲜排档": [
        ("红膏炝蟹", "咸鲜", 68),
        ("白灼基围虾", "咸鲜", 88),
        ("葱油海瓜子", "咸鲜", 38),
        ("清蒸梭子蟹", "咸鲜", 120),
        ("海蜇皮", "咸酸", 28),
        ("椒盐皮皮虾", "咸鲜", 58),
    ],
    "海鲜面馆": [
        ("海鲜面", "咸鲜", 25),
        ("黄鱼面", "咸鲜", 35),
        ("梭子蟹面", "咸鲜", 45),
        ("虾干面", "咸鲜", 28),
        ("蛤蜊面", "咸鲜", 22),
    ],
    "川菜": [
        ("麻婆豆腐", "麻辣", 28),
        ("水煮鱼", "麻辣", 58),
        ("回锅肉", "香辣", 38),
        ("宫保鸡丁", "酸甜", 32),
        ("酸菜鱼", "酸辣", 48),
    ],
    "火锅": [
        ("牛油锅底", "麻辣", 38),
        ("毛肚", "麻辣", 28),
        ("鸭肠", "麻辣", 22),
        ("牛肉片", "咸鲜", 35),
        ("蔬菜拼盘", "清淡", 18),
    ],
    "早餐小吃": [
        ("豆浆油条", "咸甜", 8),
        ("小笼包", "咸鲜", 12),
        ("馄饨", "咸鲜", 10),
        ("葱包桧", "咸鲜", 6),
        ("糯米鸡", "咸鲜", 8),
    ],
    "西餐": [
        ("牛排", "咸鲜", 88),
        ("意大利面", "酸甜", 48),
        ("披萨", "咸鲜", 58),
        ("沙拉", "清淡", 28),
        ("奶油蘑菇汤", "咸鲜", 32),
    ],
    "日料": [
        ("寿司拼盘", "咸鲜", 68),
        ("刺身", "咸鲜", 88),
        ("天妇罗", "咸鲜", 48),
        ("拉面", "咸鲜", 38),
        ("鳗鱼饭", "咸甜", 58),
    ],
    "烧烤": [
        ("烤羊肉串", "香辣", 28),
        ("烤生蚝", "咸鲜", 38),
        ("烤韭菜", "香辣", 12),
        ("烤茄子", "香辣", 15),
        ("烤鱼", "麻辣", 48),
    ],
}

# 未知分类的默认菜品
DEFAULT_DISHES = [
    ("招牌菜", "咸鲜", 38),
    ("特色菜", "咸鲜", 48),
    ("时蔬", "清淡", 18),
    ("汤品", "咸鲜", 22),
    ("主食", "咸鲜", 15),
]


def fetch_pois(keyword, *, api_key, city=CITY, types="050000", page=1, offset=25):
    """从高德 API 搜索 POI"""
    params = {
        "key": api_key,
        "keywords": keyword,
        "city": city,
        "citylimit": "true",
        "types": types,
        "offset": offset,
        "page": page,
        "extensions": "all",
        "output": "json",
    }
    url = f"{BASE_URL}?{urllib.parse.urlencode(params)}"

    try:
        req = urllib.request.Request(url, headers={"User-Agent": "Mozilla/5.0"})
        with urllib.request.urlopen(req, timeout=10) as response:
            data = json.loads(response.read().decode("utf-8"))
            return data
    except Exception as exc:
        # 不输出可能包含请求 URL 或密钥的错误详情。
        raise SystemExit(f"搜索 POI 失败（{type(exc).__name__}），未更新餐厅数据。") from None


def fetch_all_for_keyword(keyword, *, api_key, city=CITY, max_pages=10):
    """获取某关键词的所有页结果"""
    results = []
    for page in range(1, max_pages + 1):
        data = fetch_pois(keyword, api_key=api_key, city=city, page=page)
        if not isinstance(data, dict) or data.get("status") != "1":
            raise SystemExit("高德拒绝 POI 请求；请检查 Key、白名单或用量，未更新餐厅数据。")
        pois = data.get("pois", [])
        if not pois:
            break
        for poi in pois:
            restaurant = parse_poi(poi)
            if restaurant:
                results.append(restaurant)
        if len(pois) < 25:
            break
        time.sleep(0.15)
    return results


def normalize_category(category):
    """将高德分类映射到内部分类"""
    if "海鲜" in category:
        if "面" in category or "馆" in category:
            return "海鲜面馆"
        else:
            return "海鲜排档"
    elif "川菜" in category:
        return "川菜"
    elif "火锅" in category:
        return "火锅"
    elif "早餐" in category or "小吃" in category:
        return "早餐小吃"
    elif "西餐" in category:
        return "西餐"
    elif "日料" in category or "日本" in category:
        return "日料"
    elif "烧烤" in category:
        return "烧烤"
    else:
        return "海鲜排档"  # 舟山默认海鲜类


def parse_poi(poi):
    """将单条 POI 解析为内部餐厅格式"""
    name = poi.get("name", "")
    location = poi.get("location", "")  # lng,lat
    rating = float(poi.get("biz_ext", {}).get("rating", 4.0))
    cost_str = poi.get("biz_ext", {}).get("cost", "50")
    try:
        cost = int(float(cost_str))
    except (ValueError, TypeError):
        cost = 50
    category = poi.get("type", "").split(";")[-1] if ";" in poi.get("type", "") else poi.get("type", "")
    poi_id = poi.get("id", "")

    if not location or not name:
        return None

    lng, lat = map(float, location.split(","))
    category = normalize_category(category)

    # 提取照片
    photos = poi.get("photos", []) or []
    photo_url = None
    if photos and isinstance(photos, list) and len(photos) > 0:
        photo_url = photos[0].get("url", "")

    return {
        "poi_id": poi_id,
        "name": name,
        "lat": lat,
        "lng": lng,
        "rating": rating,
        "cost": cost,
        "category": category,
        "photo_url": photo_url,
    }


def generate_dishes(category):
    """根据分类生成菜品"""
    dishes = CATEGORY_DISHES.get(category, DEFAULT_DISHES)
    # 随机选 3-5 道菜
    num_dishes = random.randint(3, 5)
    selected = random.sample(dishes, min(num_dishes, len(dishes)))
    return selected


def download_photo(url, save_path):
    """下载照片并保存到本地"""
    if not url:
        return False
    try:
        req = urllib.request.Request(url, headers={"User-Agent": "Mozilla/5.0"})
        with urllib.request.urlopen(req, timeout=15) as response:
            data = response.read()
            if len(data) < 100:
                return False
            with open(save_path, "wb") as f:
                f.write(data)
        return True
    except Exception as e:
        print(f"  照片下载失败: {e}")
        return False


def haversine_meters(lat1, lng1, lat2, lng2):
    """
    ======= 哈弗辛公式（Haversine Formula）=======
    计算地球表面两点之间的大圆距离（米）。
    
    公式：
      a = sin²(Δφ/2) + cos(φ1)·cos(φ2)·sin²(Δλ/2)
      c = 2·atan2(√a, √(1-a))
      d = R·c
    
    其中：
      φ1,φ2 = 两点的纬度（弧度）
      Δφ    = 纬度差（弧度）
      Δλ    = 经度差（弧度）
      R     = 地球半径（6371000米）
    
    相比余弦球面法，哈弗辛公式在近距离计算时数值更稳定。
    =============================================
    """
    R = 6371000.0
    phi1 = math.radians(lat1)
    phi2 = math.radians(lat2)
    dphi = math.radians(lat2 - lat1)
    dlambda = math.radians(lng2 - lng1)
    a = math.sin(dphi / 2) ** 2 + math.cos(phi1) * math.cos(phi2) * math.sin(dlambda / 2) ** 2
    c = 2 * math.atan2(math.sqrt(a), math.sqrt(1 - a))
    return R * c


def select_uniform_restaurants(restaurants, target_count):
    """
    ======= 加权最远点采样（Weighted Farthest-Point Sampling）=======
    目标：从候选集中选出 target_count 个点，满足：
      1. 地理分布尽可能均匀（覆盖整个区域）
      2. 偏向高评分的餐厅
    
    算法步骤：
      1. 从评分最高的餐厅开始
      2. 在每次迭代中，选择候选餐厅中 score 最大的：
         score = min_distance_to_selected × weight
         weight = 1.0 + rating/5.0  （评分 5.0 的权重是评分为 0 的 2 倍）
      3. 重复直到选够 target_count 个
    
    这个算法的效果：
      - 优先选距已选集合远的点 → 保证地理覆盖
      - 相同距离下优先选评分高的 → 质量偏向
      - 避免了网格方法中大量空网格（海洋区域）的问题
      - 时间复杂度 O(K·N), K=target, N=候选数
    ================================================================
    """
    if not restaurants:
        return []

    # 从评分最高的餐厅开始
    candidates = list(restaurants)
    candidates.sort(key=lambda r: -r["rating"])
    selected = [candidates[0]]
    selected_set = {id(candidates[0])}

    while len(selected) < target_count and len(selected) < len(candidates):
        best_score = -1.0
        best_r = None

        for r in candidates:
            if id(r) in selected_set:
                continue
            # 到最近已选餐厅的距离
            min_dist = min(haversine_meters(r["lat"], r["lng"], s["lat"], s["lng"]) for s in selected)
            # 评分权重：5.0 星餐厅得到 2 倍分数
            weight = 1.0 + r["rating"] / 5.0
            score = min_dist * weight

            if score > best_score:
                best_score = score
                best_r = r

        if best_r is None:
            break

        selected.append(best_r)
        selected_set.add(id(best_r))

    # 按名称排序以保证输出稳定
    selected.sort(key=lambda r: r["name"])
    return selected


def main():
    api_key = os.environ.get("AMAP_POI_API_KEY", "").strip()
    if not api_key:
        raise SystemExit("请先在本地设置 AMAP_POI_API_KEY（高德 Web 服务 Key）。")
    print(f"正在从高德 API 抓取 {CITY_NAME} 餐厅 POI...")

    all_restaurants = []

    # 按区县 adcode 搜索以获得更广覆盖
    for adcode, district_name in DISTRICTS.items():
        for keyword in KEYWORDS:
            print(f"搜索 '{keyword}' 在 {district_name} ({adcode})...")
            results = fetch_all_for_keyword(keyword, api_key=api_key, city=adcode, max_pages=4)
            print(f"  获取 {len(results)} 条结果")
            all_restaurants.extend(results)
            time.sleep(0.1)

    # 全市范围搜索
    for keyword in KEYWORDS:
        print(f"搜索 '{keyword}' 在 {CITY_NAME}...")
        results = fetch_all_for_keyword(keyword, api_key=api_key, city=CITY, max_pages=4)
        print(f"  获取 {len(results)} 条结果")
        all_restaurants.extend(results)
        time.sleep(0.1)

    print(f"\n共抓取餐厅: {len(all_restaurants)}")

    if not all_restaurants:
        raise SystemExit("未抓到餐厅，保留已有数据。")

    # 按名称去重
    seen = set()
    unique_restaurants = []
    for r in all_restaurants:
        if r["name"] not in seen:
            seen.add(r["name"])
            unique_restaurants.append(r)

    print(f"去重后: {len(unique_restaurants)}")

    # 按地理位置 + 评分均匀选取
    selected = select_uniform_restaurants(unique_restaurants, TARGET_COUNT)
    print(f"已选取 {len(selected)} 家均匀分布在舟山各地的餐厅")

    # 确保照片目录存在
    PHOTO_DIR.mkdir(parents=True, exist_ok=True)

    # 下载照片
    print("\n正在下载店面照片...")
    photo_count = 0
    for r in selected:
        if r["photo_url"]:
            ext = Path(r["photo_url"].split("?")[0]).suffix
            if ext not in [".jpg", ".jpeg", ".png", ".webp"]:
                ext = ".jpg"
            save_path = PHOTO_DIR / f"{r['poi_id']}{ext}"
            if download_photo(r["photo_url"], save_path):
                r["photo_path"] = str(save_path).replace("\\", "/")
                photo_count += 1
            else:
                r["photo_path"] = ""
        else:
            r["photo_path"] = ""
    print(f"已下载 {photo_count} 张照片到 {PHOTO_DIR}")

    # 写入 food.txt
    with open(OUTPUT_FILE, "w", encoding="utf-8") as f:
        f.write("# FoodExplorer - 舟山餐厅数据库（高德 API 真实数据）\n")
        f.write("# 格式: R|id|店名|评分|人均|最低消费|纬度|经度|分类|照片路径\n")
        f.write("#       D|餐厅id|菜品名|口味|评分|价格\n")
        f.write("# 口味: 鲜 咸 甜 辣 酸 麻 油 清淡 咸鲜 香辣 油辣 酸甜 咸甜 麻辣\n")
        f.write("# 坐标系: GCJ-02（高德坐标系）\n")
        f.write(f"# 总数: {len(selected)} 家餐厅\n\n")

        for idx, r in enumerate(selected, 1):
            min_cost = int(r["cost"] * 0.6)
            photo_path = r.get("photo_path", "")
            f.write(f"R|{idx}|{r['name']}|{r['rating']:.1f}|{r['cost']}|{min_cost}|{r['lat']:.6f}|{r['lng']:.6f}|{r['category']}|{photo_path}\n")

            # 生成菜品
            dishes = generate_dishes(r["category"])
            for dish_name, flavor, price in dishes:
                dish_rating = round(random.uniform(4.0, 5.0), 1)
                f.write(f"D|{idx}|{dish_name}|{flavor}|{dish_rating}|{price}\n")

            f.write("\n")

    print(f"\n数据已保存到 {OUTPUT_FILE}")
    print(f"餐厅总数: {len(selected)}")

    # 打印分类分布
    categories = {}
    for r in selected:
        cat = r["category"]
        categories[cat] = categories.get(cat, 0) + 1

    print("\n分类分布:")
    for cat, count in sorted(categories.items(), key=lambda x: x[1], reverse=True):
        print(f"  {cat}: {count}")


if __name__ == "__main__":
    main()
