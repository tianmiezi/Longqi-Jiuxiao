# Android app-level timings without screen recording, on the official virtual device only.
# The free-flight camera is live. Each window is non-overlapping and contains 120 intervals.
[CmdletBinding()]
param([string]$Tag='S21',[string]$Dvr='E:\DVR',[int]$Port=5580,
      [ValidateRange(4,20)][int]$Windows=8,
      [string]$Only='Grove,Estuary,Stag,Whale,Pod,Turtle,Manta,Egret,Reef,Glacier,Ocean,Peak,Lake,Marsh,Valley,Spring,Cavern,Orbit',
      [switch]$NoSound,[switch]$Resume,[switch]$NativeEyes)
$ErrorActionPreference='Stop'
if($Tag -notmatch '^[A-Za-z0-9_-]+$'){throw 'Check test label'}
if($NativeEyes -and $Tag -notmatch '^S[0-9]+(?:Fresh)?Native$'){throw 'Separate the higher resolution sites from the shipping preset'}
$eyeCheck=if($NativeEyes){'XR_VIEWS left=1920x1920 right=1920x1920'}else{'XR_VIEWS left=1536x1536 right=1536x1536'}
$root=(Resolve-Path "$PSScriptRoot\..\..").Path
$release=Get-Content "$root\Delivery\release.json" -Raw|ConvertFrom-Json
$adb="$Dvr\Sdk\platform-tools\adb.exe"
$device="emulator-$Port"
$id='com.longqi.jiuxiao.space'
if($release.package -ne $id){throw 'Unexpected package'}
$sites=[ordered]@{Grove=11;Estuary=12;Stag=13;Whale=14;Pod=15;Turtle=16;Manta=17;Egret=18;Reef=10;Glacier=2;Ocean=4;Peak=0;Lake=1;Marsh=7;Valley=3;Spring=8;Cavern=9;Orbit=5}
$dir="$root\Proof\$Tag\FreeFlight"
$out="$root\Analysis\$Tag"
[void][IO.Directory]::CreateDirectory($dir)
[void][IO.Directory]::CreateDirectory($out)
$hashPath="$dir\build.json"
if(Test-Path -LiteralPath $hashPath){
  if((Get-Content -LiteralPath $hashPath -Raw|ConvertFrom-Json).sha256 -ne $release.sha256){throw 'Do not mix different packages'}
}else{Copy-Item -LiteralPath "$root\Delivery\release.json" -Destination $hashPath}
$remote="/sdcard/Android/data/$id/files/UnrealGame/WildCape/WildCape/Saved/Logs/WildCape.log"
if(((& $adb -s $device shell getprop ro.product.device) -join '').Trim() -ne 'pico_spaceos_emulator_x86_64'){throw 'Run the specified OS 6 emulator first'}
$records=@()
$summary=@()
foreach($name in $Only.Split(',')){
   if(!$sites.Contains($name)){throw "Unknown free-flight stop $name"}
   $site=$sites[$name]
   $file="$dir\$name.log"
   if((Test-Path -LiteralPath $file) -and !$Resume){throw 'Use a new tag or -Resume'}
   if(!(Test-Path -LiteralPath $file)){
      $last=(& $adb -s $device shell pidof $id) -join ''
      & "$PSScriptRoot\Play.ps1" -Area $site -Proof -NativeEyes:$NativeEyes -NoSound:$NoSound -Port $Port -Dvr $Dvr
      $timer=[Diagnostics.Stopwatch]::StartNew()
      $goal=$Windows*120
      $peerFile="$dir\$name-host.csv"
      . "$PSScriptRoot\HostLoad.ps1"
      Save-FlightHostSample
      $enough=$false
      Start-Sleep -Milliseconds 6000
      $process=(& $adb -s $device shell pidof $id) -join ''
      if(!$process -or $process -eq $last){throw "Could not start $name"}
      do{
          Save-FlightHostSample
          $line=(& $adb -s $device shell "grep 'XR_NEO_FLIGHT ' $remote | tail -n 1") -join ''
          if($line -match 'XR_NEO_FLIGHT n=(\d+)' -and [int]$Matches[1] -ge $goal){$enough=$true;break}
          Start-Sleep -Milliseconds 2000
      }while($timer.Elapsed.TotalSeconds -lt 36+$Windows*7)
      if(!$enough -or ((& $adb -s $device shell pidof $id) -join '') -ne $process){throw "Short $name flight"}
      & $adb -s $device pull $remote $file
      if($LASTEXITCODE){throw "No log for $name"}
   }
   $log=Get-Content -LiteralPath $file -Raw
   foreach($p in 'Initialized OpenXR on Pico XRRuntime','VULKAN_ES3_1_ANDROID',$eyeCheck,"XR_DEPART stop=$site ",'XR_TRAVEL22 .+guided=0','XR_WATERS .+valid=1','XR_READY .+MV=1'){
      if($log -notmatch $p){throw "Missing $p at $name"}
   }
   if($NativeEyes -and ($log -notmatch 'XR_HMD20 .+ideal=1920x1920 runtime_density=1\.000' -or $log -match 'XR_VIEWS left=(?!1920x1920)')){throw "Wrong resolution $name"}
   if($log -match 'Fatal error|: Error:|XR_.*FAIL|default material will be used'){throw "UE errors at $name"}
   $frames=[regex]::Matches($log,'XR_NEO_FLIGHT n=(\d+) segment=(\w+) t=(\S+) app_fps=(\S+) max_ms=(\S+) calls=(\d+) triangles=(\d+) free_mib=(\d+)')
   if($frames.Count -lt $Windows){throw "Incomplete log at $name"}
   $elapsed=0.;$max=0.;$worst=1000.
   for($i=0;$i -lt $Windows;$i++){
      $g=$frames[$i].Groups
      $n=[int]$g[1].Value
      $fps=[double]$g[4].Value
      if($n -ne ($i+1)*120 -or $fps -le 0){throw "Missing interval window at $name"}
      $peak=[double]$g[5].Value
      $records+=[pscustomobject][ordered]@{
          site=$name;stop=$site;to_frame=$n;segment=$g[2].Value;seconds=[double]$g[3].Value
          app_fps=$fps;max_ms=$peak;last_calls=[int]$g[6].Value;last_tris=[int]$g[7].Value
          available_mib=[int]$g[8].Value
      }
      if($i -gt 0){
        $elapsed+=120./$fps
        $max=[Math]::Max($max,$peak)
        $worst=[Math]::Min($worst,$fps)
      }
   }
   $row=[pscustomobject][ordered]@{
       site=$name;stop=$site;first120_fps=[double]$frames[0].Groups[4].Value
       first120_max_ms=[double]$frames[0].Groups[5].Value;subsequent_frames=($Windows-1)*120
       subsequent_seconds=[Math]::Round($elapsed,3);subsequent_fps=[Math]::Round(($Windows-1)*120./$elapsed,2)
       slowest_window_fps=$worst;subsequent_max_ms=$max
   }
   $summary+=$row
   "CHECKED $name    frames=$goal   following=$($row.subsequent_fps)fps   max=$max ms"
}
$records|Export-Csv -LiteralPath "$out\FreeWindows.csv" -Encoding utf8BOM
$summary|Export-Csv -LiteralPath "$out\FreeSummary.csv" -Encoding utf8BOM
