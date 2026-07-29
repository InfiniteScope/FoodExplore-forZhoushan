# 测试 style=7 vs style=8 的瓦片效果
import urllib.request

urls = [
    ('style=7', 'https://wprd01.is.autonavi.com/appmaptile?style=7&x=6872&y=3377&z=13'),
    ('style=8', 'https://wprd01.is.autonavi.com/appmaptile?style=8&x=6872&y=3377&z=13'),
]

for name, url in urls:
    try:
        req = urllib.request.Request(url, headers={'User-Agent': 'Mozilla/5.0'})
        with urllib.request.urlopen(req, timeout=10) as r:
            data = r.read()
            print(f'{name}: 大小={len(data)}')
            if len(data) > 10000:
                print('  -> 完整地图瓦片（带背景）')
            elif len(data) > 300:
                print('  -> 部分瓦片')
            else:
                print('  -> 海洋/空白区域')
    except Exception as e:
        print(f'{name}: 错误={e}')
