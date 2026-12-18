# Reuse the camera definitions saved by the author's PC island survey.
[CmdletBinding()]
param([string]$Tag='Gauge',[string]$Only='cove3,tide2,lake0,cold2,fen2,rill2,hot4,garden5',[switch]$Resume,[string]$PC='E:/Dailywork/WildCape')
$ErrorActionPreference='Stop'
$w=(Resolve-Path "$PSScriptRoot\..\..").Path
if($Tag -notmatch '^[A-Za-z0-9_-]+$'){throw 'Name a survey'}
$dir=Join-Path $PC 'Saved/Survey'
$list=Get-Content "$dir/Angles.txt"
$entries=@()
foreach($key in $Only.Split(',')){
 if($key -notmatch '^[a-z]+\d$'){throw 'Check angle id'}
 $name='iso_sand_'+$key
 $items=@($list|Where-Object {$_ -match "^$name "})
 if($items.Length -ne 1){throw "Camera not found $name"}
 $a=$items[0] -split '\s+'
 $n=$Tag+$key
 $log="$w\Runs\$n\Flight.log"
 if($a[4] -notmatch '^(-?[0-9.]+)w$'){throw "Expected a water-relative height $name"}
 $alt=$Matches[1]
 $view="$($a[2]),$($a[3]),$alt,$($a[5])"
 if(!$Resume -or !(Test-Path -LiteralPath $log) -or !(Select-String -LiteralPath $log -Pattern 'XR_DONE.+failed=0' -Quiet)){
    & "$PSScriptRoot\Flight.ps1" -Tag $n -StudyField ([int]$a[7]) -Place $view -Look ([int]$a[6]) -Hold -Site 1 -Views -Neutral -Mono -Shots -Grade 2 -Hz 36 -Frames 170 -Width 1600 -Height 900
 }
 $line=(Select-String -LiteralPath $log -SimpleMatch 'SPACE_COMPARE f=96 ' |Select-Object -First 1).Line
 if($line -notmatch 'xyz=([0-9.-]+),([0-9.-]+),([0-9.-]+) datum=([0-9.-]+) yaw=([0-9.-]+) pitch=([0-9.-]+) fov=([0-9.-]+) err=([0-9.]+)'){throw "Missing pose $n"}
 $actual=@([double]$Matches[1],[double]$Matches[2],([double]$Matches[3]-[double]$Matches[4]),[double]$Matches[5],[double]$Matches[6],[double]$Matches[7])
 $expected=@($a[2],$a[3],$alt,$a[5],$a[6],$a[7])
 for($i=0;$i -lt 6;$i++){
   $delta=$actual[$i]-[double]$expected[$i]
   if($i -eq 3){$delta=[math]::IEEERemainder($delta,360)}
   if([math]::Abs($delta) -gt .005){throw "Camera component $i mismatch $n, delta $delta"}
 }
 if([double]$Matches[8] -gt .001){throw "Eye mismatch $n"}
 $pcFrame="$dir/$name.png";$vrFrame="$w\Runs\$n\Saved\XRProof\$($n)_0096.png"
 $entries+=[pscustomobject][ordered]@{id=$key;tag=$Tag;x=$a[2];y=$a[3];height=$alt;datum=[double]$Matches[4];yaw=$a[5];pitch=$a[6];fov=$a[7];pc_light=$a[1];pc_sha=(Get-FileHash $pcFrame).Hash;mobile_sha=(Get-FileHash $vrFrame).Hash}
 "Compared $n"
}
[void][IO.Directory]::CreateDirectory("$w\Analysis\$Tag")
$entries|Export-Csv "$w\Analysis\$Tag\Matches.csv" -Encoding utf8BOM
