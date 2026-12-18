# Run with pwsh 7.4+. Build contact sheets from unmodified game frames.
[CmdletBinding()]
param([string]$Old='Vista',[string]$New='OnyxView',[string]$Android='S21',[string]$Ride='OnyxRide',[switch]$PCOnly,[switch]$MobileOnly,[string]$Previous='')
$ErrorActionPreference='Stop'
if($PCOnly -and $MobileOnly){throw 'Pick a group.'}
if($Previous -and $Previous -notmatch '^[A-Za-z0-9_-]+$'){throw 'Invalid comparison tag'}
foreach($tag in $Old,$New,$Android,$Ride){if($tag -notmatch '^[A-Za-z0-9_-]+$'){throw 'Invalid QA tag'}}
Add-Type -AssemblyName System.Drawing
$w=(Resolve-Path "$PSScriptRoot\..\..").Path
$out="$w\Delivery"
. "$PSScriptRoot\Board.ps1"
function Compare-Landscape([string]$file,[string]$title,[object[]]$rows,[string]$prior=$Old,[string]$version='1.0.4'){
 $pic=1024
 $h=576
 Open-Board 2132 (178+$rows.Count*641)
 Draw-Legend $title 32 19 44
 Draw-Legend 'UE 5.7  ·  桌面移动渲染预览     相同起点、输入和采样帧     单眼 1600 × 900' 35 86 25 '#97B7C1'
 Draw-Legend "Space  $version" 38 133 27 '#B2C5CC'
 Draw-Legend ("Space 分支  /  "+(Get-Content "$out/release.json" -Raw | ConvertFrom-Json).version) 1080 133 27 '#F0D39A'
 $i=0
 foreach($item in $rows){
   $s,$id,$label=$item.Split('/')
   $y=180+641*$i
   $j=0
   foreach($tag in $prior,$New){
     $run=$tag+$s
     $src="$w\Runs\$run\Saved\XRProof\$($run)_$id.png"
     if(!(Select-String -LiteralPath "$w\Runs\$run\Flight.log" -Pattern 'XR_DONE.*failed=0' -Quiet)){throw "Invalid run $run"}
     $group=if($j){'UE-Space'}else{"UE-$version"}
     Draw-View $src (34+$j*1040) $y $pic $h $group $s
     $j++
   }
   Draw-Legend $label 36 ($y+586) 27 '#B3CED0'
   $i++
 }
 Save-Board $file
}
try{
 if(!$MobileOnly){
    Compare-Landscape '地表与高空' '山地、林带与大气层' @('Grove/0258/青岚  ·  树冠与山谷','Valley/0096/草谷  ·  疏林与地表投影','Marsh/0096/湿地  ·  芦苇与浅滩','Lake/0258/主湖  ·  对岸山体与湖面反射','Peak/0258/云间  ·  云底与山脊','Sky/0258/轨道  ·  行星与大气边缘')
    Compare-Landscape '水域与冰川' '海岸、浅礁与冰川' @('Sea/0096/海岸  ·  风浪与远处陆地','Reef/0258/浅礁  ·  珊瑚、水草与水下光线','Ice/0096/冰川  ·  浮冰与蓝冰断面','Spring/0258/钙华池  ·  岩层与水色','Cavern/0096/水帘洞  ·  洞口与水汽')
    Compare-Landscape '浅礁与水光' '水下、迎光海面与层云' @('Open/0096/礁间  ·  珊瑚的投影和鱼群','Garden/0156/礁底  ·  沙道与入水光束','Dive/0096/湖底  ·  石坡和水色','Light/0156/外海  ·  迎光方向的反射光带','Cumulus/0156/高空  ·  穿云途中')
    if($Previous){
        Compare-Landscape '浅海细节对照' '从沙道到海面' @('Open/0096/浅海  ·  贴底的碎石与海草','Garden/0156/珊瑚  ·  三层群落和沙道两侧的遮光','Reef/0258/近岸  ·  岩肩上的海绵与扇珊瑚','Light/0156/水面  ·  去除迎光方向的透底边界') $Previous '1.0.6'
    }
    $samples='0052/双掌张开','0084/左手握角、右手自由','0126/握住龙角','0188/两手高差控制转向','0351/双手抬高上升','0419/双手压低下潜','0498/前推加速','0591/回拉减速','0656/右手松开、停止输入','0677/双手回到追踪位置'
    Open-Board 1952 3110
    Draw-Legend '握角与骑乘' 22 16 42
    Draw-Legend 'UE 5.7    /    固定步长的双手关节模拟输入    /    单眼画面，未使用实体追踪设备' 24 80 25 '#AAC5CE'
    $i=0
    $run=$Ride+'Hands'
    if(!(Select-String -LiteralPath "$w\Runs\$run\Flight.log" -Pattern 'XR_DONE.*failed=0' -Quiet)){throw "Invalid ride $run"}
    foreach($sample in $samples){
        $n,$title=$sample.Split('/')
        $x=20+($i%2)*964
        $y=134+[int][Math]::Floor($i/2)*596
        Draw-View "$w\Runs\$run\Saved\XRProof\$($run)_$n.png" $x $y 944 531 '握角' $n
        Draw-Legend $title $x ($y+539) 25 '#CEE1DF'
        $i++
    }
    Save-Board '握角与骑乘'
 }
 if(!$PCOnly){
   $dir="$w\Proof\$Android"
   $build=Get-Content -Raw "$dir\build.json"|ConvertFrom-Json
   $rows='Lake/主湖','Ocean/海面','Reef/浅礁','Valley/草谷','Grove/青岚密林','Marsh/湿地','Spring/钙华池','Glacier/冰湖','Cavern/水帘洞','Stag/南云坪鹿群','Whale/座头鲸母子','Pod/珊瑚礁海豚群','Turtle/浅礁绿海龟','Manta/海崖蝠鲼','Egret/苇泽白鹭','Estuary/碧流河床','Peak/云间','5150-On/云层内部  ·  定高','14600-On/云顶  ·  定高','Orbit/近地轨道','Menu/启程菜单'
   Open-Board 2264 5703
   Draw-Legend '龙御九霄    /    PICO 官方模拟器运行截图' 29 18 43
   Draw-Legend "Space $($build.version)      Android Vulkan   ·   OpenXR     每眼 1536 × 1536     未裁切模拟器画面" 31 85 25 '#AAC5CE'
   $i=0
   foreach($item in $rows){
     $name,$label=$item.Split('/')
     $x=32+($i%3)*740
     $y=151+[int][Math]::Floor($i/3)*791
     $path=if($name -like '*-On'){"$dir/Plates/$name.png"}else{"$dir/$name.png"}
     Draw-View $path $x $y 720 720 'PICO-Emulator' $name
     Draw-Legend $label $x ($y+731) 28
     $i++
   }
   Save-Board '模拟器运行截图'
   $clip="$dir\Tour-record.mp4"
   if(Test-Path $clip){
     $moments=@('3/起飞','29/掠过水面','44/潜入湖底','60/出水','82/越过山脊','90/进入云层','98/云中','108/出云','120/平流层','152/大气边缘')
     Open-Board 1882 5052
     Draw-Legend '从湖面到太空' 29 16 43
     Draw-Legend "PICO 官方模拟器    /    $($build.version)    /    原始录屏时间" 33 82 25 '#B2C5CC'
     $i=0
     foreach($item in $moments){
       $time,$desc=$item.Split('/')
       $t=[int]$time
       $frame="t$time"
       $path=Join-Path $dir "$frame.png"
       & ffmpeg -loglevel error -nostdin -y -ss $t -threads 2 -i $clip -frames:v 1 -threads 2 $path
       if($LASTEXITCODE){throw 'Video decode failed.'}
       $x=31+($i%2)*920
       $y=152+[int][Math]::Floor($i/2)*975
       Draw-View $path $x $y 900 900 'PICO-Tour' $frame
       $mark=('{0:00}:{1:00}' -f [math]::Floor($t/60),($t%60))
       Draw-Legend "$mark   $desc" $x ($y+912) 28 '#CEE1DF'
       $i++
     }
     Save-Board '穿云入轨'
   }
 }
}finally{foreach($face in $fs.Values){$face.Dispose()}}
