# Generate Zhoushan restaurant data (synthesized demo data)
# Output: data/food.txt
# Format:
#   R|id|name|rating|avg_cost|min_cost|lat|lng|category
#   D|restaurant_id|dish_name|flavor|rating|price
# Flavors: 鲜 咸 甜 辣 酸 麻 油 清淡 咸鲜 香辣 油辣 酸甜 咸甜 麻辣 清淡

# Use deterministic seed for reproducible demo data
$rand = New-Object System.Random(20260713)

$OutFile = "data\food.txt"
New-Item -ItemType Directory -Force -Path "data" | Out-Null

# Real Zhoushan districts with center coordinates and restaurant count
$districts = @(
    @{ name = "定海";   lat = 30.0100; lng = 122.1050; count = 15 },
    @{ name = "沈家门"; lat = 29.9650; lng = 122.3150; count = 12 },
    @{ name = "东港";   lat = 29.9500; lng = 122.3550; count = 8  },
    @{ name = "普陀山"; lat = 30.2400; lng = 122.3800; count = 5  },
    @{ name = "朱家尖"; lat = 29.9100; lng = 122.4200; count = 5  },
    @{ name = "岱山";   lat = 30.2600; lng = 122.2000; count = 3  },
    @{ name = "嵊泗";   lat = 30.7300; lng = 122.4500; count = 2  }
)

# Restaurant name templates by category
# Each: { prefix[], core[], suffix }
$namePool = @(
    @{ cat = "海鲜排档"; pre = @("老","阿","沈家门","定海","海港","渔家"); core = @("海鲜","渔港","码头","海湾"); suf = @("排档","大排档","海鲜排档"); avgLo=60; avgHi=120; minLo=40; minHi=80;
       dishes = @(
         @("红膏炝蟹","咸鲜",4.8,68), @("白灼基围虾","咸鲜",4.6,88), @("葱油海瓜子","咸鲜",4.5,38),
         @("清蒸梭子蟹","咸鲜",4.7,120), @("海蜇皮","咸酸",4.3,28), @("红烧鲳鱼","咸甜",4.4,58),
         @("醉蟹","咸鲜",4.6,48), @("黄鱼鲞","咸鲜",4.5,45)
       ) },
    @{ cat = "海鲜面馆"; pre = @("老","阿","沈记","定海","渔家","海边"); core = @("海鲜","黄鱼","三鲜","海港"); suf = @("面馆","面店","海鲜面"); avgLo=25; avgHi=40; minLo=15; minHi=25;
       dishes = @(
         @("海鲜面","咸鲜",4.7,35), @("黄鱼面","咸鲜",4.5,32), @("三鲜面","咸鲜",4.4,28),
         @("螺蛳面","咸鲜",4.3,25), @("海鲜年糕","咸鲜",4.2,22), @("鱼片粥","清淡",4.0,18)
       ) },
    @{ cat = "海鲜烧烤"; pre = @("老","阿","渔港","海风","码头","夜排"); core = @("烧烤","串吧","海鲜","夜排"); suf = @("烧烤","烧烤店","排档"); avgLo=50; avgHi=100; minLo=30; minHi=60;
       dishes = @(
         @("烤生蚝","咸鲜",4.6,18), @("烤扇贝","咸鲜",4.5,15), @("烤大虾","咸鲜",4.7,28),
         @("烤鱿鱼","咸鲜",4.4,22), @("烤带子","咸鲜",4.3,20), @("香辣花蛤","香辣",4.5,32)
       ) },
    @{ cat = "小海鲜"; pre = @("老","阿","渔家","海味","鲜味","海港"); core = @("小海鲜","海鲜","海味","渔家"); suf = @("小炒","馆","菜馆","排档"); avgLo=50; avgHi=90; minLo=30; minHi=50;
       dishes = @(
         @("炒花蛤","香辣",4.5,28), @("酱油虾","咸鲜",4.6,48), @("葱油蛏子","咸鲜",4.4,32),
         @("凉拌海菜","酸咸",4.2,18), @("酱爆螺蛳","咸鲜",4.3,25), @("红烧杂鱼","咸甜",4.4,42)
       ) },
    @{ cat = "川菜"; pre = @("蜀","渝","川","巴蜀","老","川味"); core = @("川菜","川味","巴蜀","渝味"); suf = @("馆","菜馆","川菜馆"); avgLo=40; avgHi=80; minLo=30; minHi=50;
       dishes = @(
         @("水煮鱼","麻辣",4.7,68), @("麻婆豆腐","麻辣",4.6,28), @("回锅肉","咸甜",4.5,38),
         @("辣子鸡","香辣",4.6,42), @("夫妻肺片","麻辣",4.5,32), @("宫保鸡丁","咸甜",4.4,36)
       ) },
    @{ cat = "火锅"; pre = @("老","蜀","渝","川","海底"); core = @("火锅","麻辣烫","老灶"); suf = @("火锅","火锅店","店"); avgLo=80; avgHi=150; minLo=60; minHi=100;
       dishes = @(
         @("麻辣锅底","麻辣",4.8,48), @("肥牛卷","咸鲜",4.6,58), @("鲜毛肚","咸鲜",4.7,42),
         @("鸭肠","咸鲜",4.5,32), @("黄喉","咸鲜",4.4,38), @("脑花","咸鲜",4.3,28)
       ) },
    @{ cat = "早餐小吃"; pre = @("老","阿","早","清晨","吴","永和"); core = @("早点","早餐","小吃","点心"); suf = @("铺","店","馆","坊"); avgLo=15; avgHi=30; minLo=10; minHi=20;
       dishes = @(
         @("小笼包","咸鲜",4.7,15), @("豆浆","甜",4.3,5), @("油条","咸",4.2,4),
         @("馄饨","咸鲜",4.5,12), @("茶叶蛋","咸",4.4,5), @("粢饭糕","咸",4.3,6)
       ) },
    @{ cat = "茶餐厅"; pre = @("港","茶","老","新","悦","嘉"); core = @("茶餐","港式","茶冰"); suf = @("厅","厅店","室"); avgLo=40; avgHi=70; minLo=25; minHi=40;
       dishes = @(
         @("菠萝油","甜咸",4.6,18), @("丝袜奶茶","甜",4.7,15), @("叉烧饭","咸甜",4.5,32),
         @("西多士","甜",4.4,20), @("冻柠茶","酸甜",4.3,12), @("咖喱鱼蛋","香辣",4.4,18)
       ) },
    @{ cat = "日料"; pre = @("樱","和","鲜","极","松"); core = @("日料","寿司","刺身"); suf = @("亭","庵","屋"); avgLo=80; avgHi=200; minLo=60; minHi=120;
       dishes = @(
         @("三文鱼刺身","鲜",4.8,68), @("金枪鱼寿司","鲜",4.7,48), @("天妇罗","油咸",4.5,38),
         @("拉面","咸鲜",4.6,35), @("鳗鱼饭","咸甜",4.7,58), @("味噌汤","咸",4.2,12)
       ) },
    @{ cat = "西餐"; pre = @("老","绿","悦","格兰","海岸"); core = @("西餐","扒房","牛排"); suf = @("坊","馆","店"); avgLo=80; avgHi=200; minLo=50; minHi=100;
       dishes = @(
         @("菲力牛排","咸鲜",4.8,128), @("意式肉酱面","咸鲜",4.5,48), @("凯撒沙拉","清淡",4.3,38),
         @("玛格丽特披萨","咸鲜",4.6,68), @("奶油蘑菇汤","咸鲜",4.4,28), @("提拉米苏","甜",4.7,32)
       ) }
)

# Build restaurant list
$restaurants = @()
$id = 0
foreach ($d in $districts) {
    for ($i = 0; $i -lt $d.count; $i++) {
        $id++
        # Pick a category - weight seafood higher for Zhoushan
        $catRoll = $rand.Next(1, 101)
        if ($catRoll -le 30)      { $catIdx = 0 }   # 30% 海鲜排档
        elseif ($catRoll -le 50)  { $catIdx = 1 }   # 20% 海鲜面馆
        elseif ($catRoll -le 65)  { $catIdx = 2 }   # 15% 海鲜烧烤
        elseif ($catRoll -le 75)  { $catIdx = 3 }   # 10% 小海鲜
        elseif ($catRoll -le 82)  { $catIdx = 4 }   # 7% 川菜
        elseif ($catRoll -le 88)  { $catIdx = 5 }   # 6% 火锅
        elseif ($catRoll -le 93)  { $catIdx = 6 }   # 5% 早餐
        elseif ($catRoll -le 97)  { $catIdx = 7 }   # 4% 茶餐厅
        elseif ($catRoll -le 99)  { $catIdx = 8 }   # 2% 日料
        else                      { $catIdx = 9 }   # 1% 西餐

        $c = $namePool[$catIdx]
        $pre  = $c.pre[$rand.Next(0, $c.pre.Length)]
        $core = $c.core[$rand.Next(0, $c.core.Length)]
        $suf  = $c.suf[$rand.Next(0, $c.suf.Length)]
        $name = "$pre$core$suf"

        # Add district hint to some names for realism
        if ($rand.Next(1, 5) -eq 1) { $name = "$($d.name)$name" }

        $rating   = [math]::Round(3.5 + $rand.NextDouble() * 1.5, 1)
        $avgCost  = $rand.Next($c.avgLo, $c.avgHi + 1)
        $minCost  = $rand.Next($c.minLo, $c.minHi + 1)
        $lat = [math]::Round($d.lat + ($rand.NextDouble() - 0.5) * 0.04, 4)
        $lng = [math]::Round($d.lng + ($rand.NextDouble() - 0.5) * 0.04, 4)

        # Pick 3-5 dishes
        $numDishes = $rand.Next(3, 6)
        $dishIndices = @()
        while ($dishIndices.Count -lt $numDishes -and $dishIndices.Count -lt $c.dishes.Count) {
            $idx = $rand.Next(0, $c.dishes.Count)
            if ($dishIndices -notcontains $idx) { $dishIndices += $idx }
        }

        $dishes = @()
        foreach ($di in $dishIndices) {
            $dishes += $c.dishes[$di]
        }

        $restaurants += @{ id=$id; name=$name; rating=$rating; avg=$avgCost; min=$minCost; lat=$lat; lng=$lng; cat=$c.cat; dishes=$dishes }
    }
}

# Write food.txt
$lines = @()
$lines += "# FoodExplorer - Zhoushan Restaurant Database (Synthesized Demo Data)"
$lines += "# Format: R|id|name|rating|avg_cost|min_cost|lat|lng|category"
$lines += "#         D|restaurant_id|dish_name|flavor|rating|price"
$lines += "# Flavors: 鲜 咸 甜 辣 酸 麻 油 清淡 咸鲜 香辣 油辣 酸甜 咸甜 麻辣"
$lines += "# Coordinates: WGS84 lat/lng (for OSM Web Mercator projection)"
$lines += "# NOTE: Data is synthesized for course project demonstration."
$lines += ""

foreach ($r in $restaurants) {
    $lines += "R|$($r.id)|$($r.name)|$($r.rating)|$($r.avg)|$($r.min)|$($r.lat)|$($r.lng)|$($r.cat)"
    foreach ($dish in $r.dishes) {
        $drating = [math]::Round($dish[2] + ($rand.NextDouble() - 0.5) * 0.4, 1)
        $lines += "D|$($r.id)|$($dish[0])|$($dish[1])|$drating|$($dish[3])"
    }
}

Set-Content -Path $OutFile -Value $lines -Encoding UTF8
Write-Output "Generated $($restaurants.Count) restaurants to $OutFile"
$totalDishes = 0
foreach ($r in $restaurants) { $totalDishes += $r.dishes.Count }
Write-Output "Total dishes: $totalDishes"
Write-Output "Total lines: $($lines.Count)"

# Category distribution
Write-Output ""
Write-Output "Category distribution:"
$restaurants | Group-Object cat | Sort-Object Count -Descending | ForEach-Object {
    Write-Output ("  {0}: {1}" -f $_.Name, $_.Count)
}
Write-Output ""
Write-Output "District distribution:"
$districts | ForEach-Object {
    $cnt = ($restaurants | Where-Object { $_.lat -ge ($_.lat - 0.03) -and $_.lat -le ($_.lat + 0.03) }).Count
    Write-Output ("  {0}: {1} restaurants" -f $_.name, $_.count)
}
