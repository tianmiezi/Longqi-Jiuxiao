[CmdletBinding()]
param([string]$Old='S17',[string]$New='S21')
$ErrorActionPreference='Stop'
if($Old -notmatch '^S\d+$' -or $New -notmatch '^S\d+$'){throw 'Use milestone tags'}
$w=(Resolve-Path -LiteralPath "$PSScriptRoot\..\..").Path
$out="$w\Delivery"
Add-Type -AssemblyName System.Drawing
. "$PSScriptRoot\Board.ps1"
$score=@(Import-Csv -LiteralPath "$w\Analysis\$New\CloudBoundary.csv"|Where-Object { $_.altitude_m -eq 11000 -and $_.pass -eq 'Column' })
if($score.Count -ne 2){throw 'Missing results'}
try{
 Open-Board 1936 2190
 Draw-Legend '穿过高云时的采样分界' 27 14 43
 Draw-Legend 'PICO 模拟器  ·  海拔 11,000 米  ·  平视   /   可在右侧云团观察横向分界' 29 82 26 '#A6C9D5'
 $j=0
 foreach($k in $Old,$New){
    $base="$w\Proof\$k"
    $ap=Get-Content "$base\Installed.json" -Raw|ConvertFrom-Json
    if((Get-Content "$base\Plates\Complete.json" -Raw|ConvertFrom-Json).apk_sha256 -ne $ap.sha256){throw "Mismatched application $k"}
    $x=28+$j*950
    Draw-Legend ("Space  "+$ap.version) $x 137 31 $(if($j){'#F3D197'}else{'#D4DEDF'})
    Draw-View "$base\Plates\11000-On.png" $x 198 928 928 '穿云分界' "$k-11000"
    $row=$score[$j]
    $tag=$row.tag
    $file="$w\Runs\$tag\Saved\XRProof\$($tag)_0358.png"
    if((Get-FileHash -LiteralPath $file).Hash -ne $row.png_sha256){throw "Source PNG has changed for $k"}
    Draw-View $file $x 1262 928 522 '穿云分界' "$k-Level"
    $rate=([double]$row.percent_over4).ToString('0.00')
    $a=([double]$row.edge_rgb).ToString('0.00')
    $b0=([double]$row.neighboring_rgb).ToString('0.00')
    Draw-Legend "跨过旧分界   $a   /   邻近区域   $b0" $x 1812 31
    Draw-Legend "相邻行差值大于 4 的列占比     $rate%" $x 1884 29 '#A6C9D5'
    $j++
 }
 Draw-Legend '桌面 UE 移动预览   /   相同眼位与 94° 水平视场角' 28 1171 32
 Draw-Legend '测量只取第二排原图。沿旧算法改变步数的射线角度，对每一列找出分界两边的相邻像素，' 28 2010 28 '#B2C7CC'
 Draw-Legend '取 RGB 三通道中最大的绝对差，再对 1,440 列求平均。邻近区域取上下各 6 行。单位为 0–255 色阶。' 28 2066 28 '#B2C7CC'
 Save-Board '穿云分界修正'
}finally{foreach($f in $fs.Values){$f.Dispose()}}
