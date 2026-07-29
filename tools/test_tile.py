import urllib.request
url = 'https://webrd01.is.autonavi.com/appmaptile?style=8&x=1717&y=843&z=11'
try:
    req = urllib.request.Request(url, headers={'User-Agent': 'Mozilla/5.0'})
    with urllib.request.urlopen(req, timeout=10) as r:
        print(f'Status: {r.status}')
        print(f'Content-Length: {r.headers.get("Content-Length", "unknown")}')
        data = r.read()
        print(f'Data length: {len(data)}')
except Exception as e:
    print(f'Error: {e}')
