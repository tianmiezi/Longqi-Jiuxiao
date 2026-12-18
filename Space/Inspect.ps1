# Use PowerShell 7.4+ for byte-preserving adb output redirection.
[CmdletBinding()]
param([string]$Tag='S23',[int]$Port=5580,[string]$Dvr='E:\DVR',[string]$Only='Lake,Ocean,Reef,Glacier,Valley,Grove,Estuary,Stag,Whale,Pod,Turtle,Manta,Egret,Marsh,Cavern,Spring,Peak,Orbit,Menu',[switch]$NoSound)
$ErrorActionPreference='Stop'
if($PSVersionTable.PSVersion -lt [version]'7.4'){throw 'PowerShell 7.4+ is required for PNG redirection.'}
$w=(Resolve-Path "$PSScriptRoot\..\..").Path
$dir=Join-Path "$w\Proof" $Tag
$adb="$Dvr\Sdk\platform-tools\adb.exe"
$dev="emulator-$Port"
$id="com.longqi.jiuxiao.space"
if($Tag -notmatch '^[A-Za-z0-9_-]+$'){throw 'Bad QA tag'}
[void][IO.Directory]::CreateDirectory($dir)
$log="/sdcard/Android/data/$id/files/UnrealGame/WildCape/WildCape/Saved/Logs/WildCape.log"
foreach($row in @(@('Lake',1),@('Ocean',4),@('Reef',10),@('Glacier',2),@('Valley',3),@('Grove',11),@('Estuary',12),@('Stag',13),@('Whale',14),@('Pod',15),@('Turtle',16),@('Manta',17),@('Egret',18),@('Marsh',7),@('Cavern',9),@('Spring',8),@('Peak',0),@('Orbit',5),@('Court',19),@('Moon',20),@('MoonSprint',21),@('MoonGorge',22),@('MoonBasin',23),@('MoonCliff',24),@('MoonCrater',25),@('MoonWest',26),@('MoonFar',27),@('MoonClaws',28),@('Menu',-1))){
 $name=$row[0]
 if($name -notin $Only.Split(',')){continue}
 if(((& $adb -s $dev shell getprop ro.product.device) -join '').Trim() -ne 'pico_spaceos_emulator_x86_64'){throw 'Not a PICO emulator'}
 & "$PSScriptRoot\Play.ps1" -Dvr $Dvr -Port $Port -NoSound:$NoSound -Area $row[1] -Proof
 $watch=[Diagnostics.Stopwatch]::StartNew()
 Start-Sleep -Milliseconds 4700
 $found=$false
 do{
    $snippet=& $adb -s $dev shell "tail -n 150 $log | grep -E 'XR_TRAVEL22|XR_DEPART|XR_VIEWS|XR_READY|XR_NEO_FLIGHT' | tail -n 16"
    if(($snippet -match "XR_DEPART stop=$([math]::Max(0,$row[1])) ") -and ($snippet -match 'XR_TRAVEL22|XR_NEO_FLIGHT')){$found=$true;break}
    if($name -eq 'Menu' -and ($snippet -match 'XR_VIEWS')){$found=$true;break}
    Start-Sleep -Milliseconds 400
 }while($watch.Elapsed.TotalSeconds -lt 34)
 if(!$found){throw "No matching XR start for $name"}
 Start-Sleep -Milliseconds $(if($name -eq 'Cavern'){200}else{1500})
 if(!(& $adb -s $dev shell pidof $id)){throw "Not running: $name"}
 & $adb -s $dev exec-out screencap -p > "$dir/$name.png"
 if($LASTEXITCODE -or (Get-Item -LiteralPath "$dir/$name.png").Length -lt 40000){throw "No image for $name"}
 & $adb -s $dev pull $log "$dir/$name.log"
 $source=Get-Content -LiteralPath "$dir/$name.log"
 if(!($source -match 'XR_VIEWS left=') -or ($source -match 'XR_.*FAIL|: Error:|Fatal error')){throw "Log errors at $name"}
 $line=$source|Where-Object {$_ -match 'XR_TRAVEL22 |XR_DEPART '}|Select-Object -Last 1
 Write-Output "$name $line"
}
