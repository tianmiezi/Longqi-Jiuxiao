# Same-pose, fixed complexity, two render resolutions in both orders.
[CmdletBinding()]
param([string]$Tag='Dawnwing')
$ErrorActionPreference='Stop'
if($Tag -notmatch '^[A-Za-z0-9_-]+$'){throw 'Use a plain tag'}
$w=(Resolve-Path "$PSScriptRoot\..\..").Path
foreach($spot in 'Manta','Grove'){
  $site=if($spot -eq 'Manta'){17}else{11}
  foreach($grade in 2,0){
   foreach($take in 'LowA','HighA','HighB','LowB'){
    $pixels=if($take.StartsWith('Low')){1536}else{1920}
    $name="$Tag${spot}G${grade}$take"
    $run="$w\Runs\$name"
    if((Test-Path "$run\Flight.log") -and (Select-String -LiteralPath "$run\Flight.log" -Pattern 'XR_DONE.+draws=0.+failed=0' -Quiet) -and
       (Test-Path "$run\Overlap.csv") -and !(Import-Csv "$run\Overlap.csv")){continue}
    & "$PSScriptRoot\Flight.ps1" -Tag $name -Site $site -Grade $grade -Frames 1800 -Hz 72 -Width (2*$pixels) -Height $pixels -Hold -Views -Look 0 -Neutral -FastCores
    if((Import-Csv "$run\Overlap.csv")){throw "Concurrent benchmark $name"}
   }
  }
}
python -B "$PSScriptRoot\ScaleSpots.py" $Tag
if($LASTEXITCODE){throw 'Resolution proof failed'}
