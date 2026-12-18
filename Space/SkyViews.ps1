# UE, development and editor only. Field of view override for lunar analysis.
[CmdletBinding()]
param([string]$Tag='Luna',[switch]$Resume,[string]$Only='415,490,580,Earth14,Earth580,Outer10,Outer201,Rim20,Rim110')
$ErrorActionPreference='Stop'
if($Tag -notmatch '^[A-Za-z0-9_-]+$'){throw 'Invalid tag'}
$w=(Resolve-Path "$PSScriptRoot\..\..").Path
foreach($k in $Only.Split(',')){
   if($k -notmatch '^(Earth|Outer|Rim)?(\d{1,4})$'){throw 'Use seconds in the test day'}
   $s=[int]$Matches[2]
   $outer=$k.StartsWith('Outer')
   $clean=$outer -or $k.StartsWith('Rim')
   $zoom=!$clean -and !$k.StartsWith('Earth')
   $h=if($zoom){325000}elseif($outer){9060000}else{455000}
   $yaw=if($clean){0}else{21}
   $look=if($outer){-89}else{-52}
   $side=if($clean){115}else{79}
   $t=$Tag+$k
   $log="$w\Runs\$t\Flight.log"
   if($Resume -and (Test-Path -LiteralPath $log) -and (Select-String -LiteralPath $log -Pattern 'XR_DONE.+failed=0' -Quiet)){continue}
   & "$PSScriptRoot\Flight.ps1" -Tag $t -Lunar:$zoom -PlanetCheck:$clean -SkyTime $s -Site 1 -Frames 170 -Grade 2 -Hz 36 -Width 1600 -Height 900 -Views -Shots -Mono -Neutral -Hold -Place "2370,0,$h,$yaw" -Look $look -Side $side
   if(!(Select-String -LiteralPath $log -Pattern 'XR_LUN[A-Z]+27' -Quiet)){throw "Check ephemeris in $t"}
}
