# Run the shipped tour without adb frame capture. Use Inspect.ps1 separately.
[CmdletBinding()]
param([Parameter(Mandatory=$true)][string]$Tag,[string]$Dvr='E:\DVR',[int]$Port=5580,[switch]$NoSound,[switch]$Views,[int]$InstalledTestCode=0,[switch]$LegacyIce,[switch]$NativeEyes,[switch]$FromPanel)
$ErrorActionPreference='Stop'
if($Tag -notmatch '^[A-Za-z0-9_-]+$'){throw 'Invalid result label'}
$w=(Resolve-Path "$PSScriptRoot\..\..").Path
$release=Get-Content "$w\Delivery\release.json" -Raw|ConvertFrom-Json
if($InstalledTestCode){
    # An archived capture may only run against the version already installed
    # by a separate emulator test. This switch never installs or downgrades.
    if($InstalledTestCode -lt 104 -or $InstalledTestCode -ge $release.code) {throw 'Invalid comparison version'}
    $release=Get-Content -Raw -LiteralPath "$w\Builds\Milestones\$InstalledTestCode-Delivery\release.json"|ConvertFrom-Json
    if($release.code -ne $InstalledTestCode -or $release.package -ne 'com.longqi.jiuxiao.space'){throw 'Wrong milestone'}
}
$adb="$Dvr\Sdk\platform-tools\adb.exe"
$emu="emulator-$Port"
$pkg="com.longqi.jiuxiao.space"
$base="/sdcard/Android/data/$pkg/files/UnrealGame/WildCape/WildCape/Saved"
$target="$w\Proof\$Tag"
$file="$w\Trace\$Tag-em.log"
if(Test-Path -LiteralPath "$target\Emulator.csv"){throw 'Use a fresh QA label.'}
[void][IO.Directory]::CreateDirectory($target)
if($FromPanel -and ($Port -ne 5580 -or $InstalledTestCode -or $LegacyIce -or $NativeEyes)){throw 'Use the current app on the local emulator with default eye buffers for menu proof'}
& "$PSScriptRoot\Play.ps1" -Dvr $Dvr -Port $Port -Tour:(!$FromPanel) -PanelConfirm:$FromPanel -Proof -NoSound:$NoSound -InstalledTestCode $InstalledTestCode -LegacyIce:$LegacyIce -NativeEyes:$NativeEyes
if(((& $adb -s $emu shell getprop ro.product.device) -join '').Trim() -ne 'pico_spaceos_emulator_x86_64'){throw 'Expected a PICO emulator'}
$timer=[Diagnostics.Stopwatch]::StartNew()
# A second emulator or editor can change measured timing. Capture only names
# and process times, with no action on other workloads. Never scale these
# measurements into claimed headset results.
$peerFile="$target\HostPeers.csv"
. "$PSScriptRoot\HostLoad.ps1"
Save-FlightHostSample
$finished=$false
if($FromPanel){
   # Allow the normal cabin to finish a few seconds of foreground streaming.
   # Only the owned simulator with this app focused receives a confirm key.
   $abs=(Resolve-Path $w).Path
   $owned=@(Get-CimInstance Win32_Process -Filter "Name='qemu-system-x86_64.exe'" |Where-Object {
       $_.ExecutablePath -like "$abs\Kit\*" -and $_.CommandLine -match '(?:^|\s)-port\s+5580(?:\s|$)'})
   if($owned.Count -ne 1){throw 'Expected exactly one private PICO simulator'}
   Start-Sleep -Seconds 6
   $process=((& $adb -s $emu shell pidof $pkg)-join '').Trim()
   if(!$process){throw 'Game is not running'}
   do{
      $ready=(& $adb -s $emu shell "grep -E 'XR_DEPART |XR_HOLD |XR_READY |XR_CHOICE |XR_REPLAY ' $base/Logs/WildCape.log | tail -n 12") -join ' '
      if($ready -match 'XR_DEPART stop=6 ' -and $ready -match 'XR_READY level=XR_World' -and $ready -match 'XR_HOLD requested=1 world=1'){break}
      if($timer.Elapsed.TotalSeconds -gt 34){throw "No welcome menu $ready"}
      Start-Sleep -Milliseconds 320
   }while($true)
   Start-Sleep -Milliseconds 3200
   $stateNow=(& $adb -s $emu shell "grep -E 'XR_HOLD |XR_CHOICE ' $base/Logs/WildCape.log | tail -1") -join ' '
   $focus=(& $adb -s $emu shell "dumpsys window | grep mCurrentFocus=") -join ' '
   if(!$focus.Contains("$pkg/") -or !$focus.Contains('GameActivity') -or $stateNow -notmatch 'XR_HOLD requested=1' -or
       ((& $adb -s $emu shell pidof $pkg)-join '').Trim() -ne $process){throw "Not at the private welcome menu $stateNow"}
   & $adb -s $emu shell input keyboard keyevent --longpress KEYCODE_ENTER
   if($LASTEXITCODE){throw 'No confirm key'}
   Start-Sleep -Milliseconds 1900
   $after=(& $adb -s $emu shell "grep -E 'XR_HOLD |XR_CHOICE |XR_TRAVEL22 ' $base/Logs/WildCape.log | tail -n 10") -join ' '
   if($after -notmatch 'XR_CHOICE page=0 index=0 .+XR_HOLD requested=0 world=0'){throw "No confirmed start $after"}
   "Welcome panel start verified on $emu"
}else{Start-Sleep -Seconds 13}
do{
  Save-FlightHostSample
  $pidNow=(& $adb -s $emu shell pidof $pkg)
  if(!$pidNow){throw "Lost $pkg before completion"}
  # The flight continues after saving; later status lines must not mask the CSV.
  $lines=(& $adb -s $emu shell "grep -E 'XR_NEO_FLIGHT |XR_TRAVEL22 |XR_FINISH |XR_CSV ' $base/Logs/WildCape.log | tail -n 24")
  $state=($lines -match 'XR_CSV saved=.+count=[0-9]{4,}' | Select-Object -Last 1)
  if(!$state){$state=($lines|Select-Object -Last 1)}
  if($state -match 'XR_CSV saved=.+/XRFrames/(XR_World-\d+-\d+-\d+.csv) count=(\d{4,})'){
    $csv=$Matches[1]
    $n=[int]$Matches[2]
    $finished=$true
    break
  }
  $state
  Start-Sleep -Seconds 8
}while($timer.Elapsed.TotalSeconds -lt 378)
& $adb -s $emu pull "$base/Logs/WildCape.log" $file
if($LASTEXITCODE -or !$finished){throw 'Did not receive the flight log or CSV marker.'}
$log=Get-Content $file -Raw
foreach($word in 'Initialized OpenXR on Pico XRRuntime','XR_WATERS .+valid=1','XR_VIEWS left=\d+x\d+ right=\d+x\d+','XR_FINISH level=XR_World t=\d+\.\d+ steps=127','XR_CSV saved=.+/XRFrames/'){
 if($log -notmatch $word){throw "Missing $word"}
}
if(!$InstalledTestCode){
 $stamp=if($LegacyIce){'SPACE_ICE legacy face='}else{'SPACE_ICE resident id='}
 if(!$log.Contains($stamp) -or $log.Contains('SPACE_ICE fallback')){throw "Check the glacier data in $file"}
}
if($NativeEyes -and $log -notmatch 'XR_BUFFER request=100\.0 effective_setting=100\.0'){throw 'The eye-buffer request was ignored.'}
if($log -match ': Error:|Fatal error|XR_.*FAIL'){throw "Unreal logged errors at $file"}
& $adb -s $emu pull "$base/XRFrames/$csv" "$target/Emulator.csv"
if($LASTEXITCODE -or $n -lt 1000 -or ([IO.File]::ReadAllLines("$target/Emulator.csv").Length - 1) -ne $n){throw 'CSV length does not match'}
$release |ConvertTo-Json |Set-Content -LiteralPath "$target\build.json" -Encoding ascii
"Verified $n intervals in $Tag for $($release.apk)"
if($Views -and !$InstalledTestCode){& "$PSScriptRoot\Inspect.ps1" -Dvr $Dvr -Tag $Tag -Port $Port -NoSound:$NoSound}
