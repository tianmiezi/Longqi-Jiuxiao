# Reproducible comparisons. Run one UE process at a time, including the reference.
[CmdletBinding()]
param([string]$Tag='Azure',[string]$Reference='',[string]$Only='Reef,Grove,Cumulus,Surf,Granite,A,Eyes,EyesB,B,High,Live',[switch]$Resume,[switch]$FastCores,[switch]$ReverseFocus)
$ErrorActionPreference='Stop'
$homeDir=(Resolve-Path "$PSScriptRoot\..\..").Path
if(!$Reference){$Reference="$homeDir\Reference104"}
if($Tag -notmatch '^[a-zA-Z0-9_-]+$' -or !(Test-Path -LiteralPath "$Reference\WildCape.uproject")){throw 'Check tag and 1.0.4 reference'}
$groups=@('Reef','Grove','Cumulus','Surf','Granite','A','Eyes','EyesB','B','High','HighEyes','HighEyesB','Live')
function Move-OverlappingFlight([string]$Label){
 if($Label -notmatch '^[a-zA-Z0-9_-]+$'){throw 'Invalid test folder'}
 $root=(Resolve-Path -LiteralPath "$homeDir\Runs").Path
 $path=(Resolve-Path -LiteralPath "$root\$Label").Path
 if($path -ne "$root\$Label" -or (Get-Item -LiteralPath $path).LinkType){throw 'Test path changed'}
 if(!(Test-Path -LiteralPath "$path\Overlap.csv") -or !(Select-String -LiteralPath "$path\Flight.log" -Pattern 'XR_DONE.+failed=0' -Quiet)){throw 'Check the incomplete run before resuming'}
 if(!$FastCores -or !(Import-Csv -LiteralPath "$path\Overlap.csv")){return $false}
 $outside=[IO.Path]::GetFullPath("$homeDir\Analysis\ExcludedTimings")
 [void][IO.Directory]::CreateDirectory($outside)
 if((Get-Item -LiteralPath $outside).LinkType){throw 'Use a local exclusion directory'}
 $save=[IO.Path]::GetFullPath("$outside\$Label-$([datetime]::UtcNow.ToString('yyyyMMddHHmmssfff'))")
 if(!$save.StartsWith("$homeDir\Analysis\ExcludedTimings\") -or (Test-Path -LiteralPath $save)){throw 'Verify exclusion destination'}
 Move-Item -LiteralPath $path -Destination $save
 Write-Host "Excluded $Label due to a simultaneous editor or VM. Source measurements preserved."
 return $true
}
foreach($name in $Only.Split(',')){
 if($name -notin $groups){throw "Unknown group $name"}
 $phases=@('Prior','New')
 if($ReverseFocus -and $name -in 'Reef','Grove','Cumulus','Surf','Granite'){$phases=@('New','Prior')}
 $opts=@{Width=3072;Height=1536;Grade=2;Hz=72;Site=1;Frames=1800;Views=$true;Hold=$true}
 switch($name){
   'Reef'    {$opts.Site=10;$opts.Place='18061,-3447,-15,182';$opts.Look=-7}
   'Grove'   {$opts.Place='2590,388,650,-89';$opts.Look=-12;$opts.Side=4}
   'Cumulus' {$opts.Place='1080,628,5430,52';$opts.Look=-3}
   'Surf'    {$opts.Place='18258,-3205,20,182';$opts.Look=-8}
   'Granite' {$opts.Site=2;$opts.Place='-5866,-8375,3370,-116';$opts.Look=-11;$opts.Side=23}
   default {
     $opts=@{Tour=$true;Grade=2;Hz=72;Frames=17565;Site=6}
     if($name -like '*Eyes*'){$opts.Width=3072;$opts.Height=1536}
     if($name -in 'EyesB','HighEyesB','B'){$phases=@('New','Prior')}
     if($name -like 'High*'){$opts.Grade=0}
     if($name -eq 'Live'){$phases=@('New');$opts.Width=3072;$opts.Height=1536;$opts.Frames=13000}
   }
 }
 foreach($build in $phases){
   $label="$Tag$build$name"
   if($Resume -and (Test-Path -LiteralPath "$homeDir\Runs\$label\Flight.log") -and
      (Select-String -LiteralPath "$homeDir\Runs\$label\Flight.log" -Pattern 'XR_DONE.+failed=0' -Quiet)){
       if(!$FastCores -or !(Move-OverlappingFlight $label)){continue}
   }
   $src=if($build -eq 'Prior'){$Reference}else{''}
   $match=$build -eq 'New' -and $opts.Tour -and $name -ne 'Live'
   for($try=0;$try -lt 4;$try++){
     & "$PSScriptRoot\Flight.ps1" -Tag $label -Source $src -Match104:$match -FastCores:$FastCores @opts
     if(!$FastCores -or !(Move-OverlappingFlight $label)){break}
     if($try -ge 3){throw "Too many shared samples for $label"}
   }
 }
}
