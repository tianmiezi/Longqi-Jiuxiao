# Captures are recorded on the same PICO OS emulator at the same stop order.
[CmdletBinding()]
param([string]$Tag='S21')
$ErrorActionPreference='Stop'
$w=(Resolve-Path "$PSScriptRoot\..\..").Path
$out="$w\Delivery"
if($Tag -notmatch '^S[0-9]+$'){throw 'Unexpected trace tag'}
$release=Get-Content "$out\release.json" -Raw|ConvertFrom-Json
if($release.tag -ne $Tag){throw 'Current APK required'}
$proof="$w\Proof\$Tag"
$visit=Import-Csv "$w\Analysis\$Tag\Landing.csv"
if($visit.Count -ne 19 -or ($visit|Where-Object site -eq Waterfall).gallery -ne '1'){throw 'Check landing traces'}
Add-Type -AssemblyName System.Drawing
. "$PSScriptRoot\Board.ps1"
try{
  Open-Board 1872 1510
  Draw-Legend "水帘洞与浅礁    /    $($release.version)" 22 10 42
  Draw-Legend 'PICO 官方模拟器    /    连续切换 19 处地点，均取切换后约 90 帧的画面' 26 76 25 '#AAC5CD'
  $list=@(
      @('S20','Waterfall','旧版    水帘后露出空洞'),
      @($Tag,'Waterfall','新版    洞顶和石壁已就位'),
      @($Tag,'Grove','从轨道回到青岚密林'),
      @($Tag,'Reef','从主湖进入浅礁'),
      @($Tag,'Manta','从河口潜至蝠鲼水域'),
      @($Tag,'Pod','从湿地进入海豚群')
  )
  $i=0
  foreach($entry in $list){
      $x=20+($i%3)*617
      $y=134+[int][math]::Floor($i/3)*683
      $f="$w\Proof\$($entry[0])\Travel\$($entry[1]).png"
      $sha=(Import-Csv "$w\Proof\$($entry[0])\Travel\Visits.csv"|Where-Object site -eq $entry[1]).png_sha256
      if($sha -ne (Get-FileHash -LiteralPath $f).Hash){throw "Not the captured image $f"}
      Draw-View $f $x $y 600 600 '连续换景' "$($entry[0])-$($entry[1])"
      Draw-Legend $entry[2] $x ($y+608) 27 '#DEEFEC'
      $i++
  }
  Save-Board '连续换景'
}finally{foreach($font in $fs.Values){$font.Dispose()}}
