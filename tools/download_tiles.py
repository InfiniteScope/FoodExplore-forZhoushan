#!/usr/bin/env python3
# FoodExplorer - 高德地图瓦片下载器
# 下载舟山地区 zoom 10-13 级别的地图瓦片。
# 使用高德 style=7 地图样式 (wprd0*.is.autonavi.com)
# -------------------------------

import os
import sys
import math
import urllib.request
import urllib.error
import time
from pathlib import Path

# 舟山中心坐标
CENTER_LAT = 30.01
CENTER_LNG = 122.105

# 瓦片下载设置
MIN_ZOOM = 10
MAX_ZOOM = 13
TILE_SIZE = 256
CACHE_DIR = Path("resources/map_tiles")

# 高德瓦片 URL 模板，使用 style=7 获取完整地图
TILE_URL_TEMPLATES = [
    "https://wprd01.is.autonavi.com/appmaptile?style=7&x={x}&y={y}&z={z}",
    "https://wprd02.is.autonavi.com/appmaptile?style=7&x={x}&y={y}&z={z}",
    "https://wprd03.is.autonavi.com/appmaptile?style=7&x={x}&y={y}&z={z}",
    "https://wprd04.is.autonavi.com/appmaptile?style=7&x={x}&y={y}&z={z}",
]

def lng_to_tile_x(lng, zoom):
    """将经度转换为瓦片 x 坐标"""
    return int((lng + 180.0) / 360.0 * (2 ** zoom))

def lat_to_tile_y(lat, zoom):
    """将纬度转换为瓦片 y 坐标"""
    lat_rad = math.radians(lat)
    n = 2.0 ** zoom
    return int((1.0 - math.log(math.tan(lat_rad) + 1.0 / math.cos(lat_rad)) / math.pi) / 2.0 * n)

def download_tile(z, x, y, output_path, max_retries=3):
    """下载单个瓦片，支持重试。成功返回 True"""
    output_path.parent.mkdir(parents=True, exist_ok=True)
    
    for attempt in range(max_retries):
        # 每次重试尝试不同子域名
        url_template = TILE_URL_TEMPLATES[attempt % len(TILE_URL_TEMPLATES)]
        url = url_template.format(x=x, y=y, z=z)
        
        try:
            req = urllib.request.Request(url, headers={
                'User-Agent': 'Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36',
                'Referer': 'https://www.amap.com/'
            })
            with urllib.request.urlopen(req, timeout=15) as response:
                data = response.read()
            
            # 高德对海洋/空白区域返回约179字节的透明占位符
            if len(data) < 300:
                # 保存占位符以免重复尝试
                with open(output_path, 'wb') as f:
                    f.write(data)
                return False
            
            with open(output_path, 'wb') as f:
                f.write(data)
            return True
            
        except (urllib.error.URLError, urllib.error.HTTPError, Exception) as e:
            if attempt < max_retries - 1:
                time.sleep(0.5 * (attempt + 1))  # 递增延迟
            else:
                print(f"  重试 {max_retries} 次后失败: {z}/{x}/{y} - {e}")
    
    return False

def get_tile_range(lat, lng, zoom, radius_tiles=8):
    """计算中心点周围的瓦片范围"""
    cx = lng_to_tile_x(lng, zoom)
    cy = lat_to_tile_y(lat, zoom)
    
    min_x = max(0, cx - radius_tiles)
    max_x = min(2**zoom - 1, cx + radius_tiles)
    min_y = max(0, cy - radius_tiles)
    max_y = min(2**zoom - 1, cy + radius_tiles)
    
    return min_x, max_x, min_y, max_y

def main():
    print(f"FoodExplorer 高德地图瓦片下载器")
    print(f"中心点: {CENTER_LAT}, {CENTER_LNG}")
    print(f"缩放级别: {MIN_ZOOM}-{MAX_ZOOM}")
    print(f"缓存目录: {CACHE_DIR}")
    print()
    
    total_downloaded = 0
    total_skipped = 0
    total_failed = 0
    
    for zoom in range(MIN_ZOOM, MAX_ZOOM + 1):
        # 根据缩放级别调整半径
        radius = 10 if zoom >= 12 else 8
        
        min_x, max_x, min_y, max_y = get_tile_range(CENTER_LAT, CENTER_LNG, zoom, radius)
        tile_count = (max_x - min_x + 1) * (max_y - min_y + 1)
        
        print(f"Zoom {zoom}: {tile_count} 张瓦片 (x:{min_x}-{max_x}, y:{min_y}-{max_y})")
        
        downloaded = 0
        skipped = 0
        failed = 0
        
        for x in range(min_x, max_x + 1):
            for y in range(min_y, max_y + 1):
                output_path = CACHE_DIR / str(zoom) / str(x) / f"{y}.png"
                
                # 如果已存在且不是占位符，跳过
                if output_path.exists() and output_path.stat().st_size >= 300:
                    skipped += 1
                    continue
                
                if download_tile(zoom, x, y, output_path):
                    downloaded += 1
                else:
                    failed += 1
                
                # 速率限制
                time.sleep(0.08)
        
        print(f"  已下载: {downloaded}, 跳过: {skipped}, 失败: {failed}")
        total_downloaded += downloaded
        total_skipped += skipped
        total_failed += failed
    
    print()
    print(f"总计: {total_downloaded} 下载, {total_skipped} 跳过, {total_failed} 失败")
    
    if total_failed > 0:
        print(f"\n警告: {total_failed} 张瓦片下载失败。")
        print("你可以重新运行此脚本重试失败的下载。")
    
    return 0 if total_failed == 0 else 1

if __name__ == "__main__":
    sys.exit(main())
