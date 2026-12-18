[CmdletBinding()]
param([int]$Port=5580,[string]$Dvr='E:\DVR',[switch]$NoSound,[string]$Tag='swan')
$ErrorActionPreference='Stop'
$w=(Resolve-Path "$PSScriptRoot\..\..").Path
$kit=@(Get-ChildItem -LiteralPath "$w\Kit" -Directory -Filter 'swan_*')
if($kit.Count -ne 1 -or $Tag -notmatch '^[A-Za-z0-9_-]+$'){throw 'Expected one official PICO OS 6 installation under Kit'}
$dir=$kit[0].FullName
if($Port -lt 5554 -or $Port -gt 5682 -or $Port%2){throw 'Choose a free even console port in 5554..5682'}
$adb="$Dvr\Sdk\platform-tools\adb.exe"
$devices=(& $adb devices)
if($devices -match "^emulator-$Port\s+device"){& $adb -s "emulator-$Port" shell getprop ro.product.model; return}
if([Net.NetworkInformation.IPGlobalProperties]::GetIPGlobalProperties().GetActiveTcpListeners().Port|Where-Object {$_ -in $Port,($Port+1)}){throw "The selected emulator port is in use"}
[void][IO.Directory]::CreateDirectory("$w\Trace")
$env:PATH="$Dvr\Sdk\platform-tools;$env:PATH"
$env:ANGLE_DEFAULT_PLATFORM='vulkan'
$env:VULKAN_SEQ_NO_CHECK='1'
foreach($key in 'ANDROID_HOME','ANDROID_SDK_ROOT','ANDROID_SDK_HOME','ANDROID_AVD_HOME','USER_HOME'){[Environment]::SetEnvironmentVariable($key,$null,'Process')}
$opts=@('-port',"$Port",'-no-snapshot','-camera-front','none','-camera-back','none')
if($NoSound){$opts+='-no-audio'}
$p=Start-Process -FilePath "$dir\emulator.exe" -WorkingDirectory $dir -ArgumentList $opts -WindowStyle Hidden -PassThru -RedirectStandardOutput "$w\Trace\$Tag-emu.log" -RedirectStandardError "$w\Trace\$Tag-emu.err"
"Launcher=$($p.Id) target=emulator-$Port"

