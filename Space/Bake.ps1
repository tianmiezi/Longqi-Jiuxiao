[CmdletBinding()]
param([string]$Tag='Surfaces',[string]$Reimport='',[string]$Passes='terrain,rock,leaves,water,inland,reef,basin,sky,orb,wild27,court32,moon33',[string]$Dvr='E:\DVR')
$ErrorActionPreference='Stop'
$b=(Resolve-Path "$PSScriptRoot\..").Path
$w=Split-Path -Parent $b
$env:TEMP=$env:TMP="$w\Cache\Temp"
[Environment]::SetEnvironmentVariable('UE-LocalDataCachePath',"$Dvr\DDC",'Process')
[Environment]::SetEnvironmentVariable('UE-ZenDataPath',"$Dvr\Zen",'Process')
$env:LQ_GRAPH=$Passes
if($Reimport){
 foreach($name in $Reimport.Split(',')){
    if($name -notin 'SeaSounding','CoralLight','Livery26','SpaceShelf' -or !(Test-Path -LiteralPath "$w\Cache\Survey\T_$name.tga")){throw "Expected a baked island texture for $name"}
 }
}
$env:LQ_REBAKE=$Reimport
$env:LQ_TEXTURES_ONLY='no'
$log="$w\Trace\$Tag-Mats.log"
$opt=@("$b\WildCape.uproject",'-NoAssetRegistryCache','-NoSound','-NoLiveCoding','-NoCrashDialog','-nohmd',"-ExecutePythonScript=$PSScriptRoot\Materials.py",'-nosplash','-nop4','-unattended','-nullrhi','-ddc=InstalledNoZenLocalFallback',"-abslog=$log")
$p=Start-Process -FilePath "$Dvr\UE57\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" -WindowStyle Hidden -Wait -PassThru -ArgumentList $opt
Select-String -LiteralPath $log -Pattern 'XR_MAT|XR_ASSETS_DONE|LogPython: Error|Fatal error|SPACE_SURFACE'|ForEach-Object {$_.Line}
if($p.ExitCode -ne 0 -or !(Select-String -LiteralPath $log -SimpleMatch 'XR_ASSETS_DONE' -Quiet)){throw 'Baking materials failed'}
