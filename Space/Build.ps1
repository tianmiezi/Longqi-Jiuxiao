[CmdletBinding()]
param([ValidateSet('Editor','Package','All','Native')][string]$Mode='All',[string]$Dvr='E:\DVR',[string]$Tag='S1',[int]$Jobs=3,[switch]$Iterate,[string]$ArchiveRoot="")
$ErrorActionPreference='Stop'
$root=(Get-Item -LiteralPath "$PSScriptRoot\..").FullName
$w=Split-Path -Parent $root
if($root -notmatch '^[A-Za-z]:\\[A-Za-z0-9_\\-]+$' -or $Tag -notmatch '^[A-Za-z0-9_-]+$'){throw 'Use ASCII paths without spaces and a plain build tag'}
$project="$root\WildCape.uproject"
$engine="$Dvr\UE57\Engine"
$env:ANDROID_HOME=$env:ANDROID_SDK_ROOT="$Dvr\Sdk"
$env:NDKROOT=$env:NDK_ROOT=$env:ANDROID_NDK_ROOT="$env:ANDROID_HOME\ndk\27.2.12479018"
$env:JAVA_HOME=(Get-Content -Raw "$Dvr\Index\Java.txt").Trim()
$env:GRADLE_USER_HOME="$w\Cache\Gradle"
$env:ANDROID_USER_HOME="$w\Cache\AndroidUser"
$env:TEMP=$env:TMP="$w\Cache\Temp"
$env:Path="$env:JAVA_HOME\bin;$env:ANDROID_HOME\platform-tools;$env:ANDROID_HOME\cmdline-tools\latest\bin;$env:ANDROID_HOME\build-tools\35.0.1;$env:Path"
$env:JAVA_OPTS='-Djava.net.useSystemProxies=false -Djava.net.preferIPv4Stack=true'
$env:PATHEXT='.COM;.EXE;.BAT;.CMD;.VBS;.VBE;.JS;.JSE;.WSF;.WSH;.MSC;.CPL'
[Environment]::SetEnvironmentVariable('UE-LocalDataCachePath',"$Dvr\DDC",'Process')
[Environment]::SetEnvironmentVariable('UE-ZenDataPath',"$Dvr\Zen",'Process')
if(!$ArchiveRoot){$ArchiveRoot="$w\Builds"}
$archive=[IO.Path]::GetFullPath((Join-Path $ArchiveRoot $Tag))
if($archive -match '\s'){throw 'Use an archive folder without spaces'}
foreach($f in @($env:TEMP,$env:ANDROID_USER_HOME,$env:GRADLE_USER_HOME,$archive,"$w\Trace")){[void][IO.Directory]::CreateDirectory($f)}
Push-Location -LiteralPath $root
try {
if(!(Test-Path -LiteralPath $project)){throw 'No project'}
$sdk=((Get-Content -LiteralPath $project -Raw |ConvertFrom-Json).Plugins|Where-Object Name -eq 'PICOOpenXR')
if(!$sdk.Enabled -or 'Win64' -notin $sdk.PlatformAllowList -or 'Android' -notin $sdk.PlatformAllowList){throw 'Use PICO OpenXR for both the Win64 editor and the Android target.'}
if(!(Test-Path -LiteralPath "$root\Plugins\PICOOpenXR\PICOOpenXR.uplugin")){throw 'Run SetupSDK.ps1 with the local SDK.'}
if(Select-String -LiteralPath "$root\Config\DefaultEngine.ini" -Pattern '^xr\.MobileLDRDynamicResolution=' -Quiet){throw 'UE 5.7 needs xr.MobilePrimaryScalingMode instead.'}
if($Mode -in 'All','Editor','Native'){
  $target=if($Mode -eq 'Native'){'WildCape'}else{'WildCapeEditor'}
  $platform=if($Mode -eq 'Native'){'Android'}else{'Win64'}
  & "$engine\Build\BatchFiles\Build.bat" $target $platform Development "-Project=$project" "-Log=$w\Trace\$Tag-$platform.txt" -WaitMutex -NoHotReloadFromIDE -NoEngineChanges "-MaxParallelActions=$Jobs"
  if($LASTEXITCODE){throw "Build $platform exit $LASTEXITCODE"}
}
if($Mode -in 'Package','All'){
  $params=@('BuildCookRun',"-project=$project",'-WaitForUATMutex','-noP4','-nocompile','-installed','-nocompileeditor','-skipbuildeditor','-build','-cook','-stage','-pak','-iostore','-package','-archive','-nodebuginfo','-unattended','-utf8output','-map=/Game/XR/XR_Smoke+/Game/XR/XR_River+/Game/XR/XR_Voyage+/Game/XR/XR_World',"-archivedirectory=$archive",'-clientconfig=Development','-platform=Android','-cookflavor=ASTC','-AdditionalCookerOptions=-ddc=InstalledNoZenLocalFallback -NoAssetRegistryDiscoveryCache -nohmd -NoZenAutoLaunch',"-UbtArgs=-MaxParallelActions=$Jobs -WaitMutex")
  if($Iterate){$params+='-iterate'}
  $log="$w\Trace\$Tag-Android.log"
  & "$engine\Build\BatchFiles\RunUAT.bat" @params |Tee-Object -FilePath $log
  if($LASTEXITCODE){throw "UAT exit $LASTEXITCODE"}
  if(Select-String -LiteralPath $log -Pattern '(Failed to compile Material|Default Material will be used in game|Shader compilation failures are Fatal|[.]ush:\d+:\d+: error:)' -Quiet){throw 'Cooked material failed'}
  if(Select-String -LiteralPath "$root\Config\DefaultEngine.ini" -Pattern '^xr\.MobileLDRDynamicResolution=' -Quiet){throw 'The PICO editor has written the obsolete UE 5.7 CVar again. Check SetupSDK.'}
  # The cooking host must register the plugin shader types, even on a DDC hit.
  $bin="$root\Saved\Cooked\Android_ASTC\Engine\GlobalShaderCache-VULKAN_ES3_1_ANDROID.bin"
  $shader=[Text.Encoding]::ASCII.GetString([IO.File]::ReadAllBytes($bin))
  foreach($name in 'FPICOCubemapPS','FDisplayMappingPixelShader'){
    if(!$shader.Contains($name)){throw "Missing global PICO shader $name from Android cook. Recompile Win64 Editor."}
  }
  "Global shader map checked $((Get-FileHash -LiteralPath $bin).Hash)"
  $apk=@(Get-ChildItem $archive -Recurse -File -Filter '*arm64.apk')
  if($apk.Count -ne 1){throw "APK count $($apk.Count)"}
  & "$env:ANDROID_HOME\build-tools\35.0.1\apksigner.bat" verify --verbose --print-certs $apk[0].FullName
  if($LASTEXITCODE){throw 'APK signature'}
  Get-FileHash -LiteralPath $apk[0].FullName |Format-List
}

} finally { Pop-Location }
