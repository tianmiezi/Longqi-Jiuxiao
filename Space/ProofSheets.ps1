# Assemble only direct screenshots produced by the controlled probes.
[CmdletBinding()]
param([string]$Android='S21',[string]$Ride='OnyxRide',[string]$Reach='Stone',[switch]$Cloud,[switch]$Neo,[switch]$Menus,[switch]$Channel,[switch]$Spine,[switch]$Shore,[switch]$Orbit,[switch]$Habitat,[string]$Fauna='Fjord',[string]$Sky='Umbra',
      [string]$Target='Delivery')
$ErrorActionPreference='Stop'
if(!($Cloud -or $Neo -or $Menus -or $Channel -or $Spine -or $Shore -or $Orbit -or $Habitat)){throw 'Choose Cloud, Menus or Channel'}
foreach($value in $Android,$Ride,$Reach,$Target,$Sky,$Fauna){if($value -notmatch '^[A-Za-z0-9_-]+$'){throw 'Use a plain tag'}}
Add-Type -AssemblyName System.Drawing
$w=(Resolve-Path "$PSScriptRoot\..\..").Path
$out=if($Target -eq 'Delivery'){"$w\Delivery"}else{"$w\Analysis\$Target"}
[void][IO.Directory]::CreateDirectory($out)
. "$PSScriptRoot\Board.ps1"
function Add-GamePlate([string]$name,[string]$test,[string]$tick,[string]$desc,[int]$index){
  $px=27+($index%2)*922
  $py=149+[int][math]::Floor($index/2)*568
  $log="$w\Runs\$test\Flight.log"
  if(!(Select-String -LiteralPath $log -Pattern 'XR_DONE.+failed=0' -Quiet)){throw "Failed test $test"}
  Draw-View "$w\Runs\$test\Saved\XRProof\$($test)_$tick.png" $px $py 900 506 $name "$test-$tick"
  Draw-Legend $desc $px ($py+517) 25 '#D2DFE1'
}
try{
 if($Habitat){
    Open-Board 1876 2999
    Draw-Legend '从南云坪到近海' 25 10 42
    Draw-Legend 'UE 移动预览    /    游戏实时渲染    /    1600 × 900 单眼画面' 28 73 27 '#AAC5CD'
    $frames='Ridge/0096/山麓草甸上的鹿群','Marsh/0258/湿地林缘','Surface/0096/鲸尾掠过水面','Whale/0096/水下近距离相遇','Dolphin/0166/礁石上方的海豚群','Dolphin/0258/浅滩沙道与鱼群','Turtle/0096/浅礁绿海龟','Manta/0096/蝠鲼','Egret/0096/湿地白鹭','Foam/0166/海面与远岸'
    $i=0
    foreach($item in $frames){
       $scene,$t,$desc=$item.Split('/')
       Add-GamePlate '生境' ($Fauna+$scene) $t $desc $i
       $i++
    }
    Save-Board '从山林到鲸群'
 }
 if($Neo){
    $pairs=@(Import-Csv "$w/Analysis/$Android/NeoColumns.csv")
    if($pairs.Count -ne 36){throw 'Expected 36 matched views'}
    $points='22/3,620 米  ·  云底','106/5,150 米  ·  云中','274/9,460 米  ·  云塔','442/14,600 米  ·  云顶','526/19,200 米  ·  平流层','638/26,500 米  ·  俯看远云','778/78,000 米  ·  大气边缘','974/142,000 米  ·  俯看行星'
    Open-Board 1876 (205+568*$points.Count)
    Draw-Legend '从云底到大气边缘' 25 10 42
    Draw-Legend '同一台 PC 的 UE 移动预览    /    每帧同位置、朝向与采样档位    /    1440 × 810    /    非头显实拍' 27 74 25 '#A9C7D1'
    Draw-Legend '主线程   Neo  0.28' 28 124 29
    Draw-Legend 'Space  1.0.21' 947 124 29 '#F0D39A'
    $i=0
    foreach($item in $points){
        $tick,$label=$item.Split('/')
        $row=@($pairs|Where-Object frame -eq $tick)
        if($row.Count -ne 1){throw "Missing pair $tick"}
        $j=0
        $y=186+568*$i
        foreach($kind in 'neo','space'){
            $id=$row[0].$kind
            $path="$w/Runs/$id/Saved/XRProof/$($id)_$(([int]$tick).ToString('0000')).png"
            $field=$kind+'_sha256'
            if((Get-FileHash $path).Hash -ne $row[0].$field){throw "Mismatch at $path"}
            Draw-View $path (26+922*$j) $y 900 506 '双版本云层' "$kind-$tick"
            $j++
        }
        Draw-Legend $label 27 ($y+516) 26 '#D2DFE1'
        $i++
    }
    Save-Board 'Neo与Space穿云对照'
 }
 if($Cloud){
    $d="$w\Proof\$Android\Plates"
    $manifest=Get-Content "$w\Proof\$Android\build.json" -Raw|ConvertFrom-Json
    $ev=Get-Content "$d\Complete.json" -Raw |ConvertFrom-Json
    if($manifest.sha256 -ne $ev.apk_sha256 -or $ev.count -ne 22){throw 'Mismatched cloud probe and APK'}
    $rows=@(Import-Csv "$w\Analysis\$Android\CloudAudit.csv"|Where-Object device -eq 'PICO-Emulator')
    if($rows.Count -ne 11){throw 'Incomplete paired records'}
    $labels=@('850/云底下方','3620/初入云底','5150/云层内部','9460/高处云塔','14600/云顶','26500/行星远景')
    Open-Board 1524 4992
    Draw-Legend '云海的厚度' 25 12 42
    Draw-Legend "PICO 官方模拟器   ·   $($manifest.version)   ·   相同视点和采样档位，远处云墙和大气保留" 27 73 25 '#ACC5CD'
    Draw-Legend '正常渲染' 27 127 29 '#EBCF91'
    Draw-Legend '关闭近云体积积分' 777 127 29
    $i=0
    foreach($entry in $labels){
        $height,$name=$entry.Split('/')
        $row=$rows|Where-Object altitude_m -eq $height
        $top=188+798*$i
        Draw-View "$d/$height-On.png" 26 $top 724 724 '体积云' "$height-On"
        Draw-View "$d/$height-Cut.png" 774 $top 724 724 '体积云' "$height-Cut"
        Draw-Legend "$height 米     $name" 27 ($top+738) 27
        $ratio=([double]$row.pct_max_channel_gt8).ToString('F1')
        Draw-Legend "像素变化超过 8 级的占比     $ratio %" 775 ($top+738) 24 '#B1CBCF'
        $i++
    }
    Save-Board '体积云开关对照'
    $storage="$out\原图\体积云"
    foreach($file in Get-ChildItem -LiteralPath $d -File -Filter '*.png'){Copy-Item -LiteralPath $file.FullName -Destination $storage -Force}
 }
 if($Menus){
    Open-Board 1876 1863
    Draw-Legend '暂停与操控' 25 10 42
    Draw-Legend 'UE 移动预览    /    合成手部关节和按键事件    /    原始画面' 28 73 27 '#AAC5CD'
    $list='0079/单手翻掌，唤出菜单','0135/看向设置，停留确认','0196/选择操控方式','0235/捏合确认仅手势飞行','0263/模式已保存于当前测试会话','0323/手柄依然可选地点'
    $i=0
    foreach($item in $list){
       $t,$desc=$item.Split('/')
       Add-GamePlate '操控' ($Ride+'Menu27') $t $desc $i
       $i++
    }
    Save-Board '菜单与交互'
 }
 if($Orbit){
    Open-Board 1876 1863
    Draw-Legend '云带与月相' 25 10 42
    Draw-Legend 'UE 移动预览    /    每排固定观察位置，推进模拟时间    /    前两排隐藏龙身，月面局部用 12° 视场检查' 28 73 25 '#AAC5CD'
    $i=0
    foreach($pair in 'Outer10/远轨道    10 秒','Outer201/远轨道    201 秒','Rim20/455 公里高空    20 秒','Rim110/455 公里高空    110 秒','415/月表光照    415 秒','580/月表光照    580 秒'){
       $n,$label=$pair.Split('/')
       Add-GamePlate '天象' ($Sky+$n) '0096' $label $i
       $i++
    }
    Save-Board '云带与月相'
 }
 if($Shore){
    Open-Board 1876 1863
    Draw-Legend '岸线与河床' 25 10 42
    Draw-Legend 'UE 移动预览    /    同机位、同档位    /    左列为第一次接入，右列为修正后' 28 73 27 '#AAC5CD'
    $i=0
    foreach($pair in 'Sand/865 米俯瞰海岬/共享岸线裁切和浅水色带','Crab/内湖水道/潜水时也能看到砾石和冲刷纹','Brook/水下草甸/保留水草和石块之间的细砂'){
       $n,$before,$after=$pair.Split('/')
       Add-GamePlate '岸线' ('Stream'+$n) '0258' $before $i
       $i++
       Add-GamePlate '岸线' ($Reach+$n) '0258' $after $i
       $i++
    }
    Save-Board '岸线与河床对照'
 }
 if($Spine){
    Open-Board 1876 1863
    Draw-Legend '握角回望' 25 10 42
    Draw-Legend 'UE 移动预览    /    同一次飞行向后观察，按时间排序    /    合成手部输入，72 Hz 仿真' 28 73 27 '#AAC5CD'
    $i=0
    foreach($tick in 166,233,300,367,434,501){
        $time=($tick/72).ToString('F2')
        Add-GamePlate '龙身' ($Ride+'Spine27') ($tick.ToString('0000')) "$time 秒" $i
        $i++
    }
    Save-Board '龙身连续摆动'
 }
 if($Channel){
    Open-Board 1876 1297
    Draw-Legend '顺流而下' 25 12 42
    Draw-Legend 'UE 移动预览    /    从内湖向河口潜游    /    原始画面' 27 76 27 '#AAC5CD'
    $i=0
    foreach($entry in 'Mouth/内湖水道入口','Crab/溪蟹、苔石与浅滩','Brook/水下草甸','Bank/下游砾石带'){
       $n,$label=$entry.Split('/')
       Add-GamePlate '河道' ($Reach+$n) '0258' $label $i
       $i++
    }
    Save-Board '河道与水草'
 }
}finally{foreach($face in $fs.Values){$face.Dispose()}}
