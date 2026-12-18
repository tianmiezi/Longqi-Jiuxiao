# Stage the separately installed PICO OpenXR SDK. This script is local only.
[CmdletBinding()]
param([string]$Source='D:/Longqi-XR27/Work/PICOOpenXR')
$ErrorActionPreference='Stop'
$plugin=(Resolve-Path -LiteralPath $Source).Path
$project=(Resolve-Path -LiteralPath "$PSScriptRoot/..").Path
if(!(Test-Path -LiteralPath "$project\WildCape.uproject")){throw 'Check the Space project directory'}
$descriptor="$plugin\PICOOpenXR.uplugin"
$info=Get-Content -LiteralPath $descriptor -Raw|ConvertFrom-Json
if($info.VersionName -ne '6.0.0' -or $info.EngineVersion -ne '5.7.0' -or
    (Get-FileHash -LiteralPath $descriptor).Hash -ne '1339F5D13BADFC249C1529EAC7F099BD50AB3B33A40C9E6AD7C2B2A5E70B1F95'){throw 'Require the local 6.0.0 release of PICO OpenXR for UE 5.7.'}
$to="$project\Plugins\PICOOpenXR"
if($to -eq $plugin -or ((Test-Path -LiteralPath $to) -and (Get-Item -LiteralPath $to).LinkType)){throw 'Check SDK placement'}
$files=@(Get-Item -LiteralPath $descriptor)
foreach($name in 'Source','Content','Resources','Shaders'){
 $files+=@(Get-ChildItem -LiteralPath "$plugin\$name" -File -Recurse -Force)
}
foreach($f in $files){
 $rel=[IO.Path]::GetRelativePath($plugin,$f.FullName)
 $t=[IO.Path]::GetFullPath("$to\$rel")
 if(!$t.StartsWith("$to\") -or $f.LinkType){throw 'Check SDK input'}
 if($rel -eq 'Source\PICOOpenXRRuntimeSettings\Public\PICOOpenXRRuntimeSettings.h'){
    # The UE 5.7 editor writes settings from this UPROPERTY back to the ini
    # on every cook. Migrate only our staged copy. Never edit the source SDK.
    $known='C4EE2B512C3C4EAA4423042561336E80127E5D8E12FAF4F3A52A934098656D3A'
    if((Get-FileHash -LiteralPath $f.FullName).Hash -ne $known){throw 'Review PICO resolution binding before staging a new SDK'}
    $text=[Text.Encoding]::Latin1.GetString([IO.File]::ReadAllBytes($f.FullName))
    if(([regex]::Matches($text,'xr\.MobileLDRDynamicResolution')).Count -ne 1){throw 'Check UE57 CVar replacement'}
    $bytes=[Text.Encoding]::Latin1.GetBytes($text.Replace('xr.MobileLDRDynamicResolution','xr.MobilePrimaryScalingMode'))
    $expected=[Convert]::ToHexString([Security.Cryptography.SHA256]::HashData($bytes))
    if(Test-Path -LiteralPath $t){
       if((Get-Item -LiteralPath $t).LinkType){throw 'Expected a local copy'}
       $old=(Get-FileHash -LiteralPath $t).Hash
       if($old -eq $expected){continue}
       if($old -ne $known){throw 'Unexpected changes to the local SDK header'}
    }
    [void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($t))
    [IO.File]::WriteAllBytes($t,$bytes)
    if((Get-FileHash -LiteralPath $t).Hash -ne $expected){throw 'Local CVar migration failed'}
    continue
 }
 if(!(Test-Path -LiteralPath $t)){
    [void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($t))
    Copy-Item -LiteralPath $f.FullName -Destination $t
 }
 if((Get-FileHash -LiteralPath $f.FullName).Hash -ne (Get-FileHash -LiteralPath $t).Hash){throw "SDK differs at $rel"}
}
"Verified $($files.Count) local PICO SDK files at $to"
