[CmdletBinding()]
param([string]$Tag='Ice28',[string]$Dvr='E:\DVR')
$ErrorActionPreference='Stop'
if($Tag -notmatch '^[a-zA-Z0-9_-]+$'){throw 'Check cook label'}
$project=(Resolve-Path "$PSScriptRoot\..").Path
$w=Split-Path -Parent $project
$env:TEMP=$env:TMP="$w\Cache\Temp"
[Environment]::SetEnvironmentVariable('UE-LocalDataCachePath',"$Dvr\DDC",'Process')
[Environment]::SetEnvironmentVariable('UE-ZenDataPath',"$Dvr\Zen",'Process')
$log="$w\Trace\$Tag-Ice.log"
$opt=@("$project\WildCape.uproject",'-run=XRMake','-SpaceIceBake','-NoAssetRegistryCache','-NoSound','-NoLiveCoding','-NoCrashDialog','-nohmd','-nosplash','-nop4','-unattended','-nullrhi','-ddc=InstalledNoZenLocalFallback',"-abslog=$log")
$p=Start-Process -FilePath "$Dvr\UE57\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" -WindowStyle Hidden -Wait -PassThru -ArgumentList $opt
$report=Select-String -LiteralPath $log -Pattern 'SPACE_ICE_COOK|SPACE_ICE_SAVED|Fatal error|: Error:'|ForEach-Object {$_.Line}
$report|Select-Object -Last 10
if($p.ExitCode -ne 0 -or @($report -match 'SPACE_ICE_COOK').Count -ne 4 -or !($report -match 'SPACE_ICE_SAVED count=4')){throw 'Ice conversion failed'}
foreach($line in ($report -match 'SPACE_ICE_COOK')){
 if($line -notmatch 'key=(SM_SpaceIce_\w+) source=(\d+) built=(\d+) vertices=(\d+)'){throw 'No counts'}
 $name=$Matches[1]
 if(!(Test-Path -LiteralPath "$project\Content\XRFlight\$name.uasset")){throw "Missing $name"}
}
