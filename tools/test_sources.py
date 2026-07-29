# 测试不同瓦片来源
import urllib.request

urls = [
    # 高德不同样式
    ('高德 style=8', 'https://webrd01.is.autonavi.com/appmaptile?style=8&x=1717&y=843&z=11'),
    ('高德 style=7', 'https://webrd01.is.autonavi.com/appmaptile?style=7&x=1717&y=843&z=11'),
    ('高德 style=6', 'https://webrd01.is.autonavi.com/appmaptile?style=6&x=1717&y=843&z=11'),
    # 腾讯地图
    ('腾讯', 'https://p0.map.gtimg.com/sateTiles/11/1717/843.jpg'),
    # 高德不同域名的 style=8
    ('高德 wprd', 'https://wprd01.is.autonavi.com/appmaptile?style=8&x=1717&y=843&z=11'),
]

for name, url in urls:
    try:
        req = urllib.request.Request(url, headers={'User-Agent': 'Mozilla/5.0'})
        with urllib.request.urlopen(req, timeout=10) as r:
            data = r.read()
            print(f'{name}: 状态={r.status}, 大小={len(data)}')
    except Exception as e:
        print(f'{name}: 错误={e}')
