# Exercise the installed development APK on our own OS 6 virtual device.
# Pose samples are supplied by the opt-in fixture before gesture recognition.
[CmdletBinding()]
param([string]$Tag='S21',[string]$Dvr='E:\DVR',[switch]$NoSound)
$ErrorActionPreference='Stop'
if($Tag -notmatch '^[A-Za-z0-9_-]+$'){throw 'Use a plain proof tag'}
$w=(Resolve-Path "$PSScriptRoot\..\..").Path
$folder="$w\Proof\$Tag\Cabin"
$cid='com.longqi.jiuxiao.space'
$device='emulator-5580'
$adb="$Dvr\Sdk\platform-tools\adb.exe"
$expected=Get-Content "$w\Delivery\release.json" -Raw |ConvertFrom-Json
if($expected.package -ne $cid){throw 'Unexpected package'}
$dest="$folder\Hands.mp4"
if(Test-Path $dest){throw 'Use a fresh proof tag'}
[void][IO.Directory]::CreateDirectory($folder)
$hosted=@(Get-CimInstance Win32_Process -Filter "Name='qemu-system-x86_64.exe'"|Where-Object {
   $_.ExecutablePath -like "$w\Kit\*" -and $_.CommandLine -match '(?:^|\s)-port\s+5580(?:\s|$)'
})
if($hosted.Count -ne 1 -or ((& $adb -s $device shell getprop ro.product.device)-join '').Trim() -ne 'pico_spaceos_emulator_x86_64'){throw 'Expected the local Space OS 6 emulator on 5580'}
$base="/sdcard/Android/data/$cid/files"
$log="$base/UnrealGame/WildCape/WildCape/Saved/Logs/WildCape.log"
$prior=(& $adb -s $device shell pidof $cid) -join ''
& "$PSScriptRoot\Play.ps1" -Area 1 -Proof -NoSound:$NoSound -CabinProof
$apk=((& $adb -s $device shell pm path $cid)-join '').Trim()
if($apk -notmatch '^package:/data/app/\S+/base\.apk$'){throw 'Missing game package'}
$time=[Diagnostics.Stopwatch]::StartNew()
$ok=$false
Start-Sleep -Milliseconds 3050
do{
 $proc=(& $adb -s $device shell pidof $cid) -join ''
 $info=(& $adb -s $device shell "grep -E 'SPACE_CABIN |XR_DEPART |XR_VIEWS ' $log |head -5") -join ' '
 if($proc -and $proc -ne $prior -and $info.Contains('SPACE_CABIN input=synthetic_joints device=emulator') -and $info.Contains('XR_VIEWS left=')){$ok=$true;break}
 Start-Sleep -Milliseconds 190
}while($time.Elapsed.TotalSeconds -lt 36)
if(!$ok){throw "Could not verify the test on $device. $info"}
$focus=(& $adb -s $device shell "dumpsys window | grep 'mCurrentFocus='") -join ''
if(!$focus.Contains("$cid/") -or !$focus.Contains('GameActivity')){throw 'App is not focused'}
$movie="$base/longqi-$Tag-Cabin.mp4"
& $adb -s $device shell screenrecord --size 1080x1080 --bit-rate 18000000 --time-limit 29 $movie
if($LASTEXITCODE -or ((& $adb -s $device shell pidof $cid) -join '') -ne $proc){throw 'Recording failed'}
& $adb -s $device pull $movie $dest
if($LASTEXITCODE){throw 'No video'}
& $adb -s $device pull $log "$folder\Replay.log"
if($LASTEXITCODE){throw 'No app log'}
$digest=((& $adb -s $device shell sha256sum ($apk.Substring(8)))-join ' ').Split(' ')[0]
if($digest -ne $expected.sha256){throw 'Version mismatch'}
$expected|ConvertTo-Json|Set-Content "$folder\Build.json" -Encoding utf8NoBOM
$video=(& ffprobe -v error -select_streams v:0 -show_entries stream=duration,nb_frames,width,height -of json $dest|ConvertFrom-Json).streams[0]
if($video.width -ne 1080 -or $video.height -ne 1080 -or [double]$video.duration -lt 27 -or [int]$video.nb_frames -lt 500){throw 'Short recording'}
$raw=Get-Content -LiteralPath "$folder\Replay.log" -Raw
if($raw -match ': Error:|Fatal error|XR_.*FAIL|SPACE_CABIN incomplete'){throw 'Inspect errors in Replay.log'}
$match='XR_PALM27 single open palm','XR_GAZE27 page=0 row=2 pinch=0','XR_GAZE27 page=2 row=0 pinch=1','XR_GAZE27 page=6 row=3 pinch=1','XR_GAZE27 page=2 row=7 pinch=1','XR_GAZE27 page=0 row=1 pinch=1','XR_GAZE27 page=1 row=6 pinch=1','XR_GAZE27 page=5 row=\d+ pinch=1','XR_GAZE27 page=10 row=3 pinch=1','XR_TRAVEL destination=/Game/XR/XR_World stop=17','XR_DEPART stop=17 ','SPACE_ARRIVE stop=17 map_reused=1 underwater=1 reduced=1','XR_TRAVEL22 .+phase=Underwater'
$p=0
foreach($pattern in $match){
   $m=[regex]::Match($raw.Substring($p),$pattern)
   if(!$m.Success){throw "Failed step $pattern"}
   $p+=$m.Index+$m.Length
}
if(([regex]::Matches($raw,'XR_READY level=').Count -ne 1) -or $raw.Contains('XR_BUFFER request=') -or ($raw -match 'XR_VIEWS left=(?!1536x1536)')){throw 'Recheck map reuse and the eye buffer during travel'}
if(($raw -match 'XR_SOURCE27 applied=') -or $raw -notmatch 'XR_POOL29 frame=\d+ stage=Menu .+ over=0 ' -or $raw -match 'XR_POOL29 .+ over=[1-9]'){throw 'State, telemetry or pool issue'}
$glove=[regex]::Matches($raw,'SPACE_HAND t=(\S+) f=(\d+) grip=(\d+) show=(\d+) yaw=(\S+) climb=(\S+) page=(-?\d+) step=(-?\d+)')
$handRows=foreach($s in $glove){
 $r=$s.Groups
 [pscustomobject]@{seconds=[double]$r[1].Value;frame=[int]$r[2].Value;grip=[int]$r[3].Value;visible=[int]$r[4].Value;turn=[double]$r[5].Value;pitch=[double]$r[6].Value;page=[int]$r[7].Value;step=[int]$r[8].Value}
}
$handRows|Export-Csv -LiteralPath "$folder\HandPose.csv" -Encoding utf8BOM
$grasped=@($handRows|Where-Object {$_.grip -eq 3 -and $_.visible -eq 1})
if($grasped.Count -lt 4 -or ($grasped|Measure-Object turn -Maximum).Maximum -le .25 -or ($grasped|Measure-Object turn -Minimum).Minimum -ge -.25 -or ($grasped|Measure-Object pitch -Maximum).Maximum -le .14){throw 'Insufficient two-hand motion'}
"Cabin replay verified. $($grasped.Count) two-hand samples, 8 menu choices and landing at 17."
