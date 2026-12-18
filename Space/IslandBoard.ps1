# Raw SM6 and mobile-preview shots, paired by the actual orbit-free camera.
[CmdletBinding()]
param([string]$Tag='Witness21')
$ErrorActionPreference='Stop'
if($Tag -notmatch '^[a-zA-Z0-9]+$'){throw 'Check label'}
Add-Type -AssemblyName System.Drawing
$w=(Resolve-Path "$PSScriptRoot\..\..").Path
$base="$w\Analysis\$Tag"
$out="$w\Delivery"
. "$PSScriptRoot\Board.ps1"
$tests=Import-Csv -LiteralPath "$base\MatchedScenes.csv"
if($tests.Count -ne 20){throw 'The paired set must contain twenty views'}
$groups=@(
    @('PC与Space飞行视野','林冠与山脊','canopy/青岚密林','basin/主湖','delta/苇泽','spring/钙华池','floe/冰湖','snowcap/雪山'),
    @('PC与Space海天','水面、礁群与云塔','tide/外海','glare/迎光海面','shoal/浅礁水道','garden/珊瑚台地','deep/礁壁','pass/云层内部'),
    @('PC与Space同机位','岸带与水底','cove3/浅湾','tide2/迎风滩','fen2/湿地','cold2/冰湖岸带','lake0/主湖岸带','rill2/溪床','hot4/温泉','garden5/高地水池')
)
try{
 foreach($group in $groups){
    $sites=@($group[2..($group.Count-1)])
    Open-Board 2010 (220+$sites.Count*610)
    Draw-Legend $group[1] 32 16 46
    Draw-Legend '相同坐标、相对水位、朝向与视场角。保留生境物件。光照、植被位置及动态效果各自独立。' 34 82 29 '#A9C8D0'
    Draw-Legend 'PC 原版   /   UE 5.7 · SM6' 34 143 32
    Draw-Legend 'Space 1.0.21   /   UE 移动预览 · 高画质' 1015 143 32 '#EAD199'
    $i=0
    foreach($pair in $sites){
       $key,$label=$pair.Split('/')
       $row=@($tests|Where-Object id -eq $key)
       if($row.Count -ne 1){throw "Unknown shot $key"}
       $r=$row[0]
       $left="$base\DesktopFrames\full_$key.png"
       $right="$w\Runs\$($r.tag)\Saved\XRProof\$($r.tag)_0166.png"
       if((Get-FileHash $left).Hash -ne $r.pc_sha -or (Get-FileHash $right).Hash -ne $r.mobile_sha){throw "Image changed $key"}
       $y=202+$i*610
       Draw-View $left 32 $y 960 540 'PC完整场景' $key
       Draw-View $right 1016 $y 960 540 'Space高画质' $key
       $sign=if([double]$r.height -ge 0){'+'}else{''}
       Draw-Legend ("{0:D2}    {1}      /     {2}{3} m     ·     {4}°" -f ($i+1),$label,$sign,$r.height,$r.fov) 33 ($y+552) 26 '#D5E2DD'
       $i++
    }
    Save-Board $group[0]
 }
}finally{foreach($font in $fs.Values){$font.Dispose()}}
