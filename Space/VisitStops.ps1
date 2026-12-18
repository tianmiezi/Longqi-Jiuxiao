# Verify that large cross-map jumps keep the original OpenXR eye buffers.
# Fixed destinations are requested only in the opt-in virtual-device run.
[CmdletBinding()]
param([ValidatePattern('^[A-Za-z0-9_-]+$')][string]$Tag='S21',[string]$Dvr='E:\DVR',[switch]$NoSound,[switch]$Film)
$ErrorActionPreference='Stop'
if($PSVersionTable.PSVersion -lt [version]'7.4'){throw 'Use PS 7.4+ for lossless capture'}
$w=(Resolve-Path "$PSScriptRoot\..\..").Path
$folder="$w\Proof\$Tag\Travel"
if(Test-Path -LiteralPath "$folder\Visits.csv"){throw 'Please select a new tag'}
[void][IO.Directory]::CreateDirectory($folder)
$device='emulator-5580'
$adb="$Dvr\Sdk\platform-tools\adb.exe"
$pkg='com.longqi.jiuxiao.space'
$log="/sdcard/Android/data/$pkg/files/UnrealGame/WildCape/WildCape/Saved/Logs/WildCape.log"
$meta=Get-Content "$w\Delivery\release.json" -Raw|ConvertFrom-Json
if($meta.package -ne $pkg -or ((& $adb -s $device shell getprop ro.product.device)-join '').Trim() -ne 'pico_spaceos_emulator_x86_64'){throw 'Use only the Space simulator'}
$owner=@(Get-CimInstance Win32_Process -Filter "Name='qemu-system-x86_64.exe'"|Where-Object {
   $_.ExecutablePath -like "$w\Kit\*" -and $_.CommandLine -match '(?:^|\s)-port\s+5580(?:\s|$)'
})
if($owner.Count -ne 1){throw 'Local emulator unavailable'}
$stops=10,5,11,14,3,0,12,17,2,8,4,16,9,7,15,18,13,1,6
$names='Peak','Lake','Glacier','Valley','Ocean','Orbit','Tour','Marsh','Spring','Waterfall','Reef','Grove','Estuary','Stag','Whale','Pod','Turtle','Manta','Egret'
& "$PSScriptRoot\Play.ps1" -Area 1 -Proof -VisitProof -NoSound:$NoSound
$time=[Diagnostics.Stopwatch]::StartNew()
$rows=@()
$index=0
$deadline=48.
try{
 Start-Sleep -Seconds 5
 $proc=(& $adb -s $device shell pidof $pkg) -join ''
 if(!$proc){throw 'The app is not running'}
 if($Film){
    $movie="/sdcard/Android/data/$pkg/files/longqi-$Tag-Travel.mp4"
    $capture=Start-Process -FilePath $adb -WindowStyle Hidden -PassThru -ArgumentList @('-s',$device,'shell','screenrecord','--size','1080x1080','--bit-rate','16000000','--time-limit','98',$movie)
 }
 while($index -lt $stops.Count){
   $line=(& $adb -s $device shell "tail -n 140 $log|grep 'SPACE_VISIT '|tail -1") -join ''
   if($line -match 'SPACE_VISIT index=(\d+) stop=(\d+) wet=(\d+) reduced=(\d+) height_m=([0-9.-]+) f=(\d+)'){
      $snap=$Matches
      $id=[int]$snap[1]
      if($id -eq $index){
         $stop=[int]$snap[2]
         $name=$names[$stop]
         $isWater=[int]($stop -in 10,14,15,16,17)
         if($stop -ne $stops[$index] -or [int]$snap[4] -ne 1 -or [int]$snap[3] -ne $isWater){throw "Unexpected site state $line"}
         if(((& $adb -s $device shell pidof $pkg) -join '') -ne $proc){throw 'Process changed'}
         $png="$folder\$name.png"
         & $adb -s $device exec-out screencap -p > $png
         if($LASTEXITCODE -or (Get-Item $png).Length -lt 16000){throw "Bad travel screenshot $name"}
         $rows+=[pscustomobject][ordered]@{index=$index;site=$name;stop=$stop;frame=[int]$snap[6];height_m=[double]$snap[5];wet=$isWater;reduced=[int]$snap[4];game_ms=0.;png_sha256=(Get-FileHash -LiteralPath $png).Hash}
         "$index $name $line"
         $index++
         $deadline=$time.Elapsed.TotalSeconds+32.
      }elseif($id -gt $index -and $index -gt 0){throw "Missed landing $index before $id"}
   }
   if($time.Elapsed.TotalSeconds -gt $deadline){throw "No matching landing $index"}
   Start-Sleep -Milliseconds 285
 }
}finally{
 & $adb -s $device pull $log "$folder\Visits.log"
 if($Film -and $capture){
    if(!$capture.WaitForExit(109000) -or $capture.ExitCode){throw 'Recording failed'}
    & $adb -s $device pull $movie "$folder\Travel.mp4"
    if($LASTEXITCODE){throw 'No travel video'}
 }
}
$raw=Get-Content "$folder\Visits.log" -Raw
$done=[regex]::Matches($raw,'SPACE_ARRIVE stop=(\d+) map_reused=1 underwater=(\d+) reduced=1 game_ms=([0-9.]+)')
if($done.Count -ne 19 -or [regex]::Matches($raw,'XR_READY level=').Count -ne 1 -or ($raw -match 'XR_VIEWS left=(?!1536x1536)|XR_BUFFER request=|: Error:|Fatal error|XR_.*FAIL|XR_POOL29 .+ over=[1-9]')){throw 'Travel integrity failure'}
for($j=0;$j -lt $rows.Count;$j++){
   $entry=$done[$j].Groups
   if([int]$entry[1].Value -ne $rows[$j].stop -or [int]$entry[2].Value -ne $rows[$j].wet){throw "Wrong first frame at $j"}
   $rows[$j].game_ms=[double]$entry[3].Value
}
$path=((& $adb -s $device shell pm path $pkg |Select-Object -First 1) -replace '^package:','').Trim()
if($path -notmatch '^/data/app/\S+/base\.apk$' -or ((& $adb -s $device shell sha256sum $path)-join '').Split(' ')[0] -ne $meta.sha256){throw 'Wrong app'}
$rows|Export-Csv -LiteralPath "$folder\Visits.csv" -Encoding utf8BOM
$meta|ConvertTo-Json|Set-Content "$folder\Build.json" -Encoding utf8NoBOM
"Completed $($rows.Count) destinations without resetting the swapchain."
