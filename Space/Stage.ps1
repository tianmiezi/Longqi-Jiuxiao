[CmdletBinding()]
param([Parameter(Mandatory=$true)][string]$Tag,[string]$ArchiveRoot="")
$ErrorActionPreference='Stop'
$w=(Resolve-Path "$PSScriptRoot\..\..").Path
if($Tag -notmatch '^[A-Za-z0-9_-]+$'){throw 'Use a plain test label.'}
$folder=Join-Path $w 'Delivery'
[void][IO.Directory]::CreateDirectory($folder)
$cfg=Get-Content -LiteralPath "$PSScriptRoot\..\Config\DefaultEngine.ini"
$version=(($cfg | Where-Object {$_ -match '^VersionDisplayName='}) -split '=')[-1].Trim()
$code=[int](($cfg | Where-Object {$_ -match '^StoreVersion='}) -split '=')[-1]
if($version -notmatch '^\d+\.\d+\.\d+$' -or !$code){throw 'Unexpected build version'}
if(!$ArchiveRoot){$ArchiveRoot="$w\Builds"}
$apk=Get-Item -LiteralPath "$ArchiveRoot\$Tag\Android_ASTC\WildCape-arm64.apk"
if(!(Select-String -LiteralPath "$w\Trace\$Tag-Android.log" -SimpleMatch 'BUILD SUCCESSFUL' -Quiet)){throw 'No successful build'}
$sha=(Get-FileHash -LiteralPath $apk.FullName -Algorithm SHA256).Hash
$name="Longqi-Space-$version-arm64.apk"
$target=Join-Path $folder $name
if(!(Test-Path -LiteralPath $target)){ Copy-Item -LiteralPath $apk.FullName -Destination $target }
if((Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash -ne $sha){throw 'Release checksum mismatch'}
$spec=[ordered]@{package='com.longqi.jiuxiao.space';apk=$name;version=$version;code=$code;bytes=$apk.Length;sha256=$sha;tag=$Tag}
"$sha  $name"|Set-Content -LiteralPath "$folder\SHA256.txt" -Encoding ASCII
$spec | ConvertTo-Json |Set-Content -LiteralPath "$folder\release.json" -Encoding ASCII
foreach($entry in @(@('Play',''),@('Tour','-Tour'),@('Peak','-Area 0'),@('Lake','-Area 1'),@('Valley','-Area 3'),@('Grove','-Area 11'),@('Estuary','-Area 12'),@('Stag','-Area 13'),@('Whale','-Area 14'),@('Pod','-Area 15'),@('Turtle','-Area 16'),@('Manta','-Area 17'),@('Egret','-Area 18'),@('Court','-Area 19'),@('Moon','-Area 20'),@('MoonSprint','-Area 21'),@('MoonGorge','-Area 22'),@('MoonBasin','-Area 23'),@('MoonCliff','-Area 24'),@('MoonCrater','-Area 25'),@('MoonWest','-Area 26'),@('MoonFar','-Area 27'),@('MoonClaws','-Area 28'),@('Ocean','-Area 4'),@('Marsh','-Area 7'),@('Spring','-Area 8'),@('Reef','-Area 10'),@('Glacier','-Area 2'),@('Waterfall','-Area 9'),@('Orbit','-Area 5'))){
 $lines=@('@echo off','setlocal',('powershell.exe -NoLogo -NoProfile -File "%~dp0..\Branch\Space\Play.ps1" '+$entry[1]),'if errorlevel 1 pause','endlocal')
 $lines|Set-Content -LiteralPath "$folder\$($entry[0]).cmd" -Encoding ASCII
}
$spec|ConvertTo-Json
