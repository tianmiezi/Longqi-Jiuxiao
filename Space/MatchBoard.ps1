# Paired PC references and UE ES3.1 frames. Never correct exposure or tint.
[CmdletBinding()]
param([string]$Before='Gauge',[string]$After='PearlWater',[string]$Target='Delivery',[string]$PC='E:/Dailywork/WildCape')
$ErrorActionPreference='Stop'
foreach($t in $Before,$After,$Target){if($t -notmatch '^[A-Za-z0-9_-]+$'){throw 'Invalid tag'}}
Add-Type -AssemblyName System.Drawing
$w=(Resolve-Path "$PSScriptRoot\..\..").Path
$out=if($Target -eq 'Delivery'){"$w\Delivery"}else{"$w\Analysis\$Target"}
[void][IO.Directory]::CreateDirectory($out)
. "$PSScriptRoot\Board.ps1"
try{
 $rows='cove3/浅湾  ·  海面下方的生物与沙纹','tide2/迎风滩  ·  波峰与反光','fen2/湿地  ·  海面与内陆水面分离','cold2/冰湖  ·  粉砂与水色','lake0/主湖  ·  林荫与水草','rill2/溪床  ·  砾石与闪光','hot4/温泉  ·  岸底的层次','garden5/高地水池  ·  植被与水色'
 Open-Board 2520 (219+518*$rows.Count)
 Draw-Legend '岸边水域的诊断对照' 29 16 45
 Draw-Legend '左列为 PC 早期 iso_sand 调试镜头，拍摄时隐藏了 Habitat 层。后两列为 UE 移动预览。完整生境请看同机位对照。' 32 82 27 '#A9C8D0'
 Draw-Legend 'PC 调试镜头' 32 145 33
 Draw-Legend 'Space  ·  水域修正前' 859 145 33
 Draw-Legend 'Space  ·  水域修正后' 1687 145 33 '#EAD199'
 $i=0
 foreach($item in $rows){
  $name,$desc=$item.Split('/')
  $y=201+518*$i
  $ref="$PC/Saved/Survey/iso_sand_$name.png"
  $sig=(Get-FileHash -LiteralPath $ref).Hash
  $col=0
  Draw-View $ref 32 $y 800 450 'PC水域' $name
  foreach($tag in $Before,$After){
    $col++
    $run=$tag+$name
    $loc="$w/Runs/$run/Saved/XRProof/$($run)_0096.png"
    $line=@(Import-Csv "$w/Analysis/$tag/Matches.csv" | Where-Object id -eq $name)
    if($line.Length -ne 1 -or $line[0].tag -ne $tag -or $line[0].pc_sha -ne $sig -or $line[0].mobile_sha -ne (Get-FileHash $loc).Hash){throw "Source changed at $name $tag"}
    Draw-View $loc (32+$col*828) $y 800 450 "水域-$tag" $name
  }
  Draw-Legend $desc 32 ($y+462) 26 '#D5E2DD'
  $i++
 }
 Save-Board '水面修正诊断'
}finally{foreach($face in $fs.Values){$face.Dispose()}}
