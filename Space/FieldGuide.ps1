# Use both installed Android releases' captured views; preserve different
# animation times and do not interpret the Neo image as a Neo3 device test.
[CmdletBinding()]
param([string]$Tag='S21',[string]$Dvr='E:\DVR')
$ErrorActionPreference='Stop'
if($Tag -notmatch '^[a-zA-Z0-9]+$'){throw 'Check label'}
Add-Type -AssemblyName System.Drawing
$w=(Resolve-Path "$PSScriptRoot\..\..").Path
$out="$w\Delivery"
$proof="$w\Proof\$Tag"
$base="$Dvr\Delivery\0.29\Proof"
$first=Get-Content "$base\Android29.json" -Raw|ConvertFrom-Json
$second=Get-Content "$proof\Installed.json" -Raw|ConvertFrom-Json
$meta=Get-Content "$out\release.json" -Raw|ConvertFrom-Json
if($first.version -ne '0.29' -or $first.physical_neo3 -or ($first.eyes -join 'x') -ne '1536x1536' -or $second.sha256 -ne $meta.sha256 -or $Tag -ne $meta.tag){throw 'Check capture provenance'}
$poses=@(Select-String "$base\AnimalStops29.txt" -Pattern 'XR_REPLAY ' |ForEach-Object {($_.Line -split 'XR_REPLAY ')[1].Trim()})
if($poses.Count -ne 6){throw 'Check Neo landing count'}
$scenes='Stag/Stag/南云坪鹿群','Egret/Egret/苇泽白鹭','Turtle/Turtle/浅礁绿海龟','Manta/Manta/蝠鲼','Dolphins/Pod/海豚群','Whales/Whale/座头鲸母子'
$check=@()
. "$PSScriptRoot\Board.ps1"
try{
  Open-Board 1632 5290
  Draw-Legend '安卓应用实录   /   主线程与 Space 版' 27 16 42
  Draw-Legend '相同的观兽点与初始朝向。每眼 1536 × 1536。光照、动物动作和拍摄时间各自独立。' 30 75 25 '#ADCDD5'
  Draw-Legend 'Neo 0.29   /   PICO OS 6 模拟器' 30 134 30
  Draw-Legend "Space $($meta.version)   /   PICO OS 6 模拟器" 828 134 30 '#EAD199'
  $i=0
  foreach($s in $scenes){
    $a,$bkey,$caption=$s.Split('/')
    $obs=(Select-String -LiteralPath "$proof\$bkey.log" -Pattern 'XR_REPLAY ' | Select-Object -First 1).Line
    $pose=($obs -split 'XR_REPLAY ')[1].Trim()
    if($pose -ne $poses[$i]){throw "Unmatched landing $a"}
    $neoImage="$base\PICO-$a.png"
    $spaceImage="$proof\$bkey.png"
    $offset=195+848*$i
    Draw-View $neoImage 30 $offset 774 774 'Neo观兽' $bkey
    Draw-View $spaceImage 828 $offset 774 774 'Space观兽' $bkey
    Draw-Legend $caption 32 ($offset+785) 27 '#D5E2DD'
    $check+=[pscustomobject][ordered]@{location=$bkey;common_start=$pose;neo029=$first.apk_sha256;space=$second.sha256;neo_frame=(Get-FileHash $neoImage).Hash;space_frame=(Get-FileHash $spaceImage).Hash}
    $i++
  }
  $check|Export-Csv "$w\Analysis\$Tag\FieldGuide.csv" -Encoding utf8NoBOM
  Save-Board '安卓观兽对照'
}finally{foreach($font in $fs.Values){$font.Dispose()}}
