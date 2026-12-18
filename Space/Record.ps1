# Record only the game on the named, already-running, official OS 6 emulator.
# Android screenrecord has its own overhead. Do not mix with Measure.ps1.
[CmdletBinding()]
param([string]$Tag='S23',[string]$Dvr='E:\DVR',[ValidateSet('Tour','Lake','Reef','Glacier','Ocean','Spring','Marsh','Valley','Grove','Estuary','Stag','Whale','Pod','Turtle','Manta','Egret','Waterfall','Orbit','Peak','Court','Moon','MoonSprint','MoonGorge','MoonBasin','MoonCliff','MoonCrater','MoonWest','MoonFar','MoonClaws')][string]$Scene='Tour',[int]$Seconds=177)
$ErrorActionPreference='Stop'
if($Tag -notmatch '^[A-Za-z0-9_-]+$' -or $Seconds -gt 179 -or $Seconds -lt 4){throw 'Require a plain run label and 4..179 seconds.'}
$root=(Resolve-Path "$PSScriptRoot\..\..").Path
$adb="$Dvr\Sdk\platform-tools\adb.exe"
$device='emulator-5580'
$id='com.longqi.jiuxiao.space'
$dir="$root\Proof\$Tag"
[void][IO.Directory]::CreateDirectory($dir)
$remote="/sdcard/Android/data/$id/files"
$log="$remote/UnrealGame/WildCape/WildCape/Saved/Logs/WildCape.log"
$dest="$dir\$Scene-record.mp4"
if(Test-Path $dest){throw "Already recorded $dest"}
if(((& $adb -s $device shell getprop ro.product.device) -join '').Trim() -ne 'pico_spaceos_emulator_x86_64'){throw 'Refuse to record a physical headset.'}
$manifest=Get-Content "$root\Delivery\release.json" -Raw|ConvertFrom-Json
if($manifest.package -ne $id){throw 'Unexpected package.'}
$stop=@{Peak=0;Lake=1;Glacier=2;Valley=3;Ocean=4;Orbit=5;Tour=6;Marsh=7;Spring=8;Waterfall=9;Reef=10;Grove=11;Estuary=12;Stag=13;Whale=14;Pod=15;Turtle=16;Manta=17;Egret=18;Court=19;Moon=20;MoonSprint=21;MoonGorge=22;MoonBasin=23;MoonCliff=24;MoonCrater=25;MoonWest=26;MoonFar=27;MoonClaws=28}[$Scene]
# The new pid can appear while the log still contains the last scene.
$oldReady=(& $adb -s $device shell "grep 'XR_READY ' $log | tail -n 1") -join ''
$prior=(& $adb -s $device shell pidof $id) -join ''
& "$root\Delivery\$Scene.cmd"
if($LASTEXITCODE){throw "Could not start $Scene"}
$watch=[Diagnostics.Stopwatch]::StartNew()
Start-Sleep -Milliseconds 3400
$running=$false
do{
 $flight=(& $adb -s $device shell pidof $id) -join ''
 $lines=(& $adb -s $device shell "grep -E 'XR_DEPART |XR_VIEWS |XR_TRAVEL22 |XR_READY |XR_NEO_FLIGHT ' $log | head -n 9") -join ' '
 if($flight -and $flight -ne $prior -and (!$oldReady -or !$lines.Contains($oldReady)) -and $lines -match "XR_DEPART stop=$stop " -and $lines -match 'XR_READY ' -and $lines -match 'XR_VIEWS left=' -and $lines -match 'XR_TRAVEL22 |XR_NEO_FLIGHT '){$running=$true;break}
 Start-Sleep -Milliseconds 250
}while($watch.Elapsed.TotalSeconds -lt 42)
if(!$running){throw 'Could not establish that the game is rendering.'}
$dst="$remote/longqi-$Tag-$Scene.mp4"
"Begin $Scene     $lines"
& $adb -s $device shell screenrecord --size 1080x1080 --time-limit $Seconds --bit-rate 18000000 $dst
if($LASTEXITCODE){throw 'Failed to capture the Android display.'}
if(((& $adb -s $device shell pidof $id) -join '') -ne $flight){throw 'The game did not stay active throughout the capture.'}
& $adb -s $device pull $dst $dest
if($LASTEXITCODE){throw 'Failed to pull the movie.'}
& $adb -s $device pull $log "$dir\$Scene-record.log"
$stream=(& ffprobe -v error -select_streams v:0 -show_entries stream=duration,nb_frames,width,height,codec_name -of json $dest|ConvertFrom-Json).streams[0]
if($stream.width -ne 1080 -or $stream.height -ne 1080 -or [double]$stream.duration -lt $Seconds-2 -or [int]$stream.nb_frames -lt ($Seconds-2)*10){throw "Bad movie $dest"}
"RECORDED $Scene  $($stream.duration) seconds, $($stream.nb_frames) frames"
$recordLog=Get-Content "$dir\$Scene-record.log" -Raw
if($recordLog -notmatch "XR_DEPART stop=$stop " -or $recordLog -notmatch 'XR_TRAVEL22 '){throw 'Wrong scene or no frame confirms a live flight.'}
if($Scene -eq 'Tour'){
 $logs=Get-Content "$dir\$Scene-record.log" -Raw
 if($logs -notmatch 'XR_TRAVEL22 .+guided=1' -or $logs -match ': Error:|Fatal error'){throw 'Check the recorded route.'}
 Copy-Item -LiteralPath $dest -Destination "$root\Delivery\模拟器连续飞行.mp4" -Force
}
