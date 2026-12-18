# PowerShell 7.4+. Capture one real, running APK, without altering user state.
[CmdletBinding()]
param([string]$Tag='S21',[int]$Port=5580,[string]$Dvr='E:\DVR',[switch]$NoSound)
$ErrorActionPreference='Stop'
if($PSVersionTable.PSVersion -lt [version]'7.4'){throw 'Use PowerShell 7.4 or later.'}
if($Tag -notmatch '^[A-Za-z0-9_-]+$'){throw 'Bad proof tag'}
$w=(Resolve-Path "$PSScriptRoot\..\..").Path
$folder="$w\Proof\$Tag\Plates"
$dev="emulator-$Port"
$adb="$Dvr\Sdk\platform-tools\adb.exe"
$id="com.longqi.jiuxiao.space"
$log="/sdcard/Android/data/$id/files/UnrealGame/WildCape/WildCape/Saved/Logs/WildCape.log"
& "$PSScriptRoot\Play.ps1" -Port $Port -Dvr $Dvr -NoSound:$NoSound -InstallOnly
if(((& $adb -s $dev shell getprop ro.product.device) -join '').Trim() -ne 'pico_spaceos_emulator_x86_64'){throw 'Not PICO emulator'}
if(Test-Path -LiteralPath "$folder\Complete.json"){throw 'Archive or choose a new proof tag'}
[void][IO.Directory]::CreateDirectory($folder)
$meta=Get-Content -LiteralPath "$w\Delivery\release.json" -Raw|ConvertFrom-Json
$hash=$meta.sha256
if($meta.package -ne $id -or $hash -notmatch '^[a-fA-F0-9]{64}$'){throw 'Check release.json'}
$file=((& $adb -s $dev shell pm path $id|Select-Object -First 1) -replace '^package:','').Trim()
if($file -notmatch '^/data/app/\S+/base.apk$'){throw 'Check installed package path'}
$sig=((& $adb -s $dev shell sha256sum $file)-join '').Split(' ')[0]
if($LASTEXITCODE -or $sig -ne $hash){throw 'The installed package differs from the requested app. No measurement taken.'}
$receipt=[ordered]@{runtime='PICO emulator';package=$id;version=$meta.version;code=$meta.code;sha256=$sig;boot_tag=((& $adb -s $dev shell getprop ro.build.version.incremental)-join '').Trim()}
$receipt|ConvertTo-Json|Set-Content -LiteralPath "$w\Proof\$Tag\Installed.json" -Encoding utf8
$meta|ConvertTo-Json|Set-Content -LiteralPath "$w\Proof\$Tag\build.json" -Encoding utf8
"Verified installed APK $($meta.version) on $dev / $sig"
$cmd="am start -n $id/com.epicgames.unreal.GameActivity -a android.intent.action.MAIN -c com.picovr.intent.category.VR"
$cmd+=" --es cmdline '-XRDirect -XRStop=1 -SpaceProof -SpaceTextures -SpacePlates'"
& $adb -s $dev shell am force-stop $id
& $adb -s $dev shell $cmd
$elapsed=[Diagnostics.Stopwatch]::StartNew()
$index=0
$values=@(850,3620,5150,7150,9460,11000,14600,19200,26500,78000,142000)
$records=@()
$timeout=64
try{
 Start-Sleep -Seconds 4
 do{
   $line=(& $adb -s $dev shell "tail -n 110 $log | grep 'XR_PLATE id=' | tail -n 1") -join ''
   if($line -match 'XR_PLATE id=(\d+) h=(\d+) actual=([.\d]+) excluded=(\d+) pass=(\d+) quality=(\d+).*frame=(\d+)'){
     $phase=[int]$Matches[1]
     if($phase -eq $index){
        $h=$values[[int][math]::Floor($phase/2)]
        $pass=[int]($h -gt 960 -and $h -lt 26200 -and ($phase%2) -eq 0)
        if([int]$Matches[2] -ne $h -or [math]::Abs([double]$Matches[3]-$h) -gt 10 -or [int]$Matches[4] -ne ($phase%2) -or [int]$Matches[5] -ne $pass){throw "Unexpected layer state $line"}
        $label=if($phase%2){'Cut'}else{'On'}
        $shot="$folder\$h-$label.png"
        $records+=[pscustomobject]@{phase=$phase;h=$h;eye_m=[double]$Matches[3];excluded=[int]$Matches[4];layer=$pass;quality=[int]$Matches[6];frame=[int]$Matches[7];file=[IO.Path]::GetFileName($shot)}
        & $adb -s $dev exec-out screencap -p > $shot
        if($LASTEXITCODE -or (Get-Item -LiteralPath $shot).Length -lt 12000){throw "Screen capture failure at phase $phase"}
        "$index $line"
        $index++
        $timeout=$elapsed.Elapsed.TotalSeconds+55
     }elseif($phase -gt $index -and $index -gt 0){throw "Missed phase $index at $phase"}
   }
   if($elapsed.Elapsed.TotalSeconds -gt $timeout){throw "Timeout waiting for phase $index"}
   Start-Sleep -Milliseconds 300
 }while($index -lt 2*$values.Count)
}finally{
 & $adb -s $dev pull $log "$folder\Plates.log"
 $records|Export-Csv -LiteralPath "$folder\Plates.csv" -Encoding utf8
 & $adb -s $dev shell am force-stop $id
}
if(!(Select-String -LiteralPath "$folder\Plates.log" -Pattern 'XR_RESIDENT_END count=[1-9]' -Quiet) -or
   (Select-String -LiteralPath "$folder\Plates.log" -Pattern 'XR_.*FAIL|: Error:|Fatal error' -Quiet)){throw 'Check the runtime log.'}
@{count=$index;apk_sha256=$hash;device=$dev;cmd=$cmd}|ConvertTo-Json|Set-Content -LiteralPath "$folder\Complete.json" -Encoding utf8
