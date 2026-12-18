[CmdletBinding()]
param([string]$Dvr='E:\DVR',[int]$Port=5580,[switch]$Tour,[switch]$NoSound,[switch]$Proof,[int]$Area=-1,[switch]$InstallOnly,[int]$InstalledTestCode=0,[switch]$LegacyIce,[switch]$NativeEyes,[switch]$CabinProof,[switch]$VisitProof,[switch]$PanelConfirm,[switch]$LoopProof)
$ErrorActionPreference='Stop'
if($LoopProof -and (!$Proof -or !$Tour -or $Area -ge 0 -or $InstalledTestCode -or $PanelConfirm -or $VisitProof -or $CabinProof -or $LegacyIce -or $NativeEyes)){throw 'Use -LoopProof only with -Proof -Tour on the current emulator release.'}
$root=(Resolve-Path "$PSScriptRoot\..\..").Path
$package='com.longqi.jiuxiao.space'
$device="emulator-$Port"
$adb="$Dvr\Sdk\platform-tools\adb.exe"
$manifest=Get-Content -Raw -LiteralPath "$root\Delivery\release.json" | ConvertFrom-Json
if($InstalledTestCode){
    # An archived capture may only run against the version already installed
    # by a separate emulator test. This switch never installs or downgrades.
    if($InstalledTestCode -lt 104 -or $InstalledTestCode -ge $manifest.code) {throw 'Invalid comparison version'}
    $manifest=Get-Content -Raw -LiteralPath "$root\Builds\Milestones\$InstalledTestCode-Delivery\release.json"|ConvertFrom-Json
    if($manifest.code -ne $InstalledTestCode -or $manifest.package -ne 'com.longqi.jiuxiao.space'){throw 'Wrong milestone'}
}
if($manifest.package -ne $package -or $manifest.apk -notmatch '^Longqi-Space-[0-9.]+-arm64\.apk$'){throw 'Unexpected release'}
if(!(Test-Path -LiteralPath $adb)){throw "Missing local ADB: $adb"}
function Read-SpaceProperty([string]$key){
    $out=& $adb -s $device shell getprop $key 2>$null
    if($LASTEXITCODE -or !$out){return ''}
    return "$out".Trim()
}
$listed=& $adb devices
if(!($listed -match "^$device\s+")){
    & "$PSScriptRoot\Emulator.ps1" -Port $Port -Dvr $Dvr -NoSound:$NoSound -Tag "play-$Port"
}
Write-Host "Waiting for the official PICO emulator on $device."
$timer=[Diagnostics.Stopwatch]::StartNew()
do{
   $ready=(& $adb devices) -match "^$device\s+device"
   if($ready -and (Read-SpaceProperty 'sys.boot_completed') -eq '1'){break}
   Start-Sleep -Milliseconds 1000
}while($timer.Elapsed.TotalSeconds -lt 420)
if(!$ready -or (Read-SpaceProperty 'sys.boot_completed') -ne '1'){throw 'Emulator did not complete boot. Check Trace/play*.err.'}
if((Read-SpaceProperty 'ro.product.device') -ne 'pico_spaceos_emulator_x86_64'){throw 'Not a PICO Space OS emulator. No action taken.'}
function Get-SpaceVersion {
    $stamp=(& $adb -s $device shell dumpsys package $package | Select-String 'versionCode=(\d+)' | Select-Object -First 1)
    if(!$stamp){return 0}
    return [int]$stamp.Matches[0].Groups[1].Value
}
$version=Get-SpaceVersion
if($InstalledTestCode -and (!$Proof -or !$Tour -or $version -ne $InstalledTestCode)){throw 'Archived tour requires a previously installed QA build'}
if($version -gt $manifest.code){throw 'The emulator contains a newer build. Refusing to downgrade.'}
if($version -ne $manifest.code){
   $apk=Join-Path "$root\Delivery" $manifest.apk
   if((Get-FileHash -Algorithm SHA256 -LiteralPath $apk).Hash -ne $manifest.sha256){throw 'APK checksum failed'}
   Write-Host "Installing $($manifest.apk) on $device"
   & $adb -s $device install -r $apk
   if($LASTEXITCODE -or (Get-SpaceVersion) -ne $manifest.code){throw 'PICO emulator installation failed'}
}
if($InstallOnly){return}
$extra=@()
if($LoopProof){$extra+='-XRLoop'}
if($Tour -or $Area -ge 0){$extra+='-XRDirect'}
if($Area -ge 0){
  if($Area -gt 28 -or ($Area -ge 19 -and $manifest.code -lt 122)){throw 'Unknown location for this build'}
  $extra+="-XRStop=$Area"
}
if($PanelConfirm){
 if(!$Proof -or $Tour -or $Area -ge 0 -or $InstalledTestCode -or $Version -lt 121 -or $Port -ne 5580){throw 'Use only on the installed emulator build at its default welcome page'}
 # UE disables hardware keyboard events by default on Android. This opt-in
 # enables a confirm key only in this emulator process, not in the APK.
 $extra+='-DPCVars=Android.EnableHardwareKeyboard=1'
}
if($Proof){$extra+=@('-SpaceProof','-XRRecord')}
if($VisitProof){
 if($Area -ne 1 -or !$Proof -or $Tour -or $InstalledTestCode -or $LegacyIce -or $NativeEyes -or $CabinProof){throw 'Require a separate traversal proof on the simulator.'}
 $extra+='-SpaceVisitProof'
}
if($CabinProof){
 if($Area -ne 1 -or !$Proof -or $Tour -or $InstalledTestCode -or $LegacyIce -or $NativeEyes){throw 'Start the tracking replay at the lake, in a separate proof run.'}
 $extra+='-SpaceCabinProof'
}
if($NativeEyes){
 if((!$Tour -and $Area -lt 0) -or !$Proof -or $InstalledTestCode -or $LegacyIce -or $VisitProof -or $CabinProof){throw 'The 100% eye-buffer probe needs a separate development flight.'}
 $extra+='-XRNativeEyes'
}
if($LegacyIce){
 if(!$Tour -or !$Proof -or $InstalledTestCode){throw 'Ice comparison requires a development tour of this release.'}
 $extra+='-SpaceLegacyIce'
}
$line="am start -n $package/com.epicgames.unreal.GameActivity -a android.intent.action.MAIN -c com.picovr.intent.category.VR"
if($extra.Count){$line+=" --es cmdline '$($extra -join ' ')'"}
& $adb -s $device shell am force-stop $package
$out=& $adb -s $device shell $line
Write-Host $out
if($LASTEXITCODE -or $out -match 'Error:|Exception:'){throw 'Android could not start the Space build.'}
Write-Host "Longqi Space $($manifest.version) started. If the headset asks for hand tracking, choose your preferred setting."
