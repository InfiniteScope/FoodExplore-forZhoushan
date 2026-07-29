# Download Zhoushan map tiles from AMap (Gaode) dark style - works in CN network
# Style=8 is dark/night theme with Chinese labels, matches theme.h dark palette
# Note: For course project demo only. Production use requires AMap API key.
# Attribution: (c) AutoNavi (Gaode) / Data (c) http://www.geonames.org

param(
    [string]$OutRoot = "resources/map_tiles",
    [int]$MaxRetries = 3
)

$ErrorActionPreference = "Stop"

# Zhoushan coverage bounds (WGS84) - widened so panning at z=11/12 stays covered
$bounds = @{ latMin = 29.70; latMax = 30.90; lngMin = 121.40; lngMax = 122.90 }

function CalcTile($lat, $lng, $z) {
    $n = [math]::Pow(2, $z)
    $x = [math]::Floor(($lng + 180) / 360 * $n)
    $latRad = $lat * [math]::PI / 180
    $y = [math]::Floor((1 - [math]::Log([math]::Tan($latRad) + 1/[math]::Cos($latRad)) / [math]::PI) / 2 * $n)
    return @($x, $y)
}

$subdomains = @('01','02','03','04')
$si = 0
$headers = @{ "User-Agent" = "Mozilla/5.0 (Windows NT 10.0; Win64; x64)"; "Referer" = "https://gaode.com/" }

# Clean ALL old tiles to avoid mixing sources (AMap/CARTO/placeholders)
Write-Output "Cleaning all old tiles from $OutRoot ..."
if (Test-Path -LiteralPath $OutRoot) {
    Get-ChildItem -LiteralPath $OutRoot -Recurse -Filter "*.png" | ForEach-Object {
        Remove-Item -LiteralPath $_.FullName -Force
    }
}

$totalOk = 0
$totalFail = 0

foreach ($z in 10, 11, 12, 13) {
    $tl = CalcTile $bounds.latMin $bounds.lngMin $z
    $br = CalcTile $bounds.latMax $bounds.lngMax $z
    $x0 = [math]::Min($tl[0], $br[0]); $x1 = [math]::Max($tl[0], $br[0])
    $y0 = [math]::Min($tl[1], $br[1]); $y1 = [math]::Max($tl[1], $br[1])

    for ($x = $x0; $x -le $x1; $x++) {
        $dir = Join-Path $OutRoot "$z\$x"
        New-Item -ItemType Directory -Force -Path $dir | Out-Null
        for ($y = $y0; $y -le $y1; $y++) {
            $outFile = Join-Path $dir "$y.png"
            if (Test-Path -LiteralPath $outFile) { $totalOk++; continue }

            $sub = $subdomains[$si % 4]; $si++
            $url = "https://webrd$sub.is.autonavi.com/appmaptile?lang=zh_cn&size=1&scale=1&style=8&x=$x&y=$y&z=$z"

            $ok = $false
            for ($try = 1; $try -le $MaxRetries; $try++) {
                try {
                    Invoke-WebRequest -Uri $url -OutFile $outFile -Headers $headers -TimeoutSec 15 -ErrorAction Stop
                    # Valid PNG starts with 89 50 4E 47 0D 0A 1A 0A (8-byte signature)
                    # AMap returns ~179-byte transparent tiles for ocean areas - these are VALID
                    if (Test-Path -LiteralPath $outFile) {
                        $sz = (Get-Item -LiteralPath $outFile).Length
                        # 179 bytes = AMap transparent placeholder; treat as fail
                        if ($sz -ge 300) {
                            $bytes = [System.IO.File]::ReadAllBytes($outFile)[0..3]
                            if ($bytes[0] -eq 0x89 -and $bytes[1] -eq 0x50 -and $bytes[2] -eq 0x4E -and $bytes[3] -eq 0x47) {
                                $ok = $true; break
                            }
                        }
                        Remove-Item -LiteralPath $outFile -Force -ErrorAction SilentlyContinue
                    }
                } catch {
                    Start-Sleep -Milliseconds (200 * $try)
                }
            }
            if ($ok) { $totalOk++ } else { $totalFail++; Write-Warning "FAIL z=$z x=$x y=$y" }
        }
    }
    Write-Output "z=$z done. cumulative ok=$totalOk fail=$totalFail"
}

Write-Output ""
Write-Output "=== Download summary ==="
Write-Output "Success: $totalOk"
Write-Output "Failed:  $totalFail"
Write-Output "Source:  AMap dark style (style=8) with Chinese labels"
