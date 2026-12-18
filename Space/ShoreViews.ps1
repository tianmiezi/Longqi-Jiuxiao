# Controlled UE ES3.1 views in the estuary and across the shared sea/shore line.
[CmdletBinding()]
param([string]$Tag='Stream',[string]$Only='Crab,Brook,Coast,Sand,Mouth,Bank,Cape,Shelf',[switch]$Resume)
$ErrorActionPreference='Stop'
$w=(Resolve-Path "$PSScriptRoot\..\..").Path
$views=@{
 Mouth=@('3017,1102,503,0',-12,0)
 Crab=@('3509,968,500.6,-16',-16,-8)
 Brook=@('3500,975,504,-17',-16,0)
 Bank=@('8840,1888,88,5',-18,0)
 Coast=@('18450,-3525,2025,177',-39,0)
 Sand=@('18196,-3447,865,89',-55,83)
 Cape=@('13262,2487,2187,-90',-38,87)
 Shelf=@('18450,-3525,2025,90',-39,87)
}
if($Tag -notmatch '^[A-Za-z0-9_-]+$'){throw 'Invalid tag'}
foreach($k in $Only.Split(',')){
   if(!$views.ContainsKey($k)){throw "Unknown view $k"}
   $label=$Tag+$k
   $here="$w\Runs\$label"
   if($Resume -and (Test-Path -LiteralPath "$here\Flight.log") -and
      (Select-String -LiteralPath "$here\Flight.log" -Pattern 'XR_DONE.+failed=0' -Quiet)){continue}
   $c=$views[$k]
   & "$PSScriptRoot\Flight.ps1" -Tag $label -Site 1 -Frames 275 -Grade 2 -Hz 36 -Width 1600 -Height 900 -Views -Shots -Mono -Neutral -Hold -Place $c[0] -Look $c[1] -Side $c[2]
}
