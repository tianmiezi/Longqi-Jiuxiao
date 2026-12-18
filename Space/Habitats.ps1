[CmdletBinding()]
param([string]$Tag='Wild',[string]$Only='Ridge,Whale,Dolphin,Marsh,Surface,Foam,Empty,Turtle,Manta,Egret',[switch]$Resume)
$ErrorActionPreference='Stop'
if($Tag -notmatch '^[A-Za-z0-9_-]+$'){throw 'Name the run'}
$w=(Resolve-Path "$PSScriptRoot\..\..").Path
$info=@{
 Ridge=@('-1861,10259,953.4,98',-11,92,'herd')
 Whale=@('19342,-3530,-5.2,57',12,106,'whale')
 Dolphin=@('18061,-3442,-7,83',-5,89,'pod')
 Marsh=@('10157,10122,15.98,90',-14,90,'herd')
 Surface=@('19334,-3551,4.1,6',-11,93,'whale')
 Foam=@('18057,-3430,3.2,66',-24,80,'pod')
 Turtle=@('18114,-3872,-17.1,193',-4,0,'turtle')
 Manta=@('18324,-3605,-24.5,196',-3,0,'ray')
 Egret=@('10272,10114,16.8,201',0,0,'egret')
 Empty=@('-6775,-7200,5520,44',-25,12,'empty')
}
foreach($k in $Only.Split(',')){
 if(!$info.ContainsKey($k)){throw 'Invalid habitat'}
 $t=$Tag+$k
 $log="$w\Runs\$t\Flight.log"
 $v=$info[$k]
 if(!$Resume -or !(Test-Path -LiteralPath $log) -or !(Select-String -LiteralPath $log -Pattern 'XR_DONE.+failed=0' -Quiet)){
    & "$PSScriptRoot\Flight.ps1" -Tag $t -Place $v[0] -Look $v[1] -Side $v[2] -Hold -Site 1 -Views -Neutral -Mono -Shots -Grade 2 -Hz 36 -Frames 275 -Width 1600 -Height 900
 }
 $raw=Get-Content -LiteralPath $log -Raw
 if($raw -notmatch 'XR_WILD27 total_faces=\d+ proxy=\d+ deer=4 whales=2 dolphins=4 turtles=2 rays=2 egrets=5'){throw "Missing meshes $t"}
 if($v[3] -ne 'empty' -and $raw -notmatch ('XR_HABITAT27 .*\b'+$v[3]+'=[1-9]')){throw "Check visible mesh $t"}
 if($v[3] -eq 'empty' -and $raw -match 'XR_HABITAT27 visible=[1-9]'){throw 'Unexpected wildlife overhead in open sky'}
 "Checked $t"
}
