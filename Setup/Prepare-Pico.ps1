[CmdletBinding()]
param([string]$Archive=$env:LONGQI_SDK_ARCHIVE)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$expected='4645fa6d704327d771df07860b6ea63505595af97f866ddc06cd68339fe4f4e7'
$commit='85ad9be50bc822eb789d967bd24a7326457b5010'
if(!$Archive -or !(Test-Path -LiteralPath $Archive -PathType Leaf)){
 throw "Pass the official PICO archive as -Archive. See README.md, revision $commit."
}
if((Get-FileHash -Algorithm SHA256 -LiteralPath $Archive).Hash -ne $expected){throw 'Wrong SDK archive. See README.md for the exact download link and SHA-256.'}
$dest=[IO.Path]::GetFullPath((Join-Path $root 'Plugins/PICOOpenXR'))
if(!(Test-Path -LiteralPath "$root/WildCape.uproject")){throw 'Missing project file'}
if(Test-Path -LiteralPath "$dest/PICOOpenXR.uplugin"){
  if((Get-Content "$dest/PICOOpenXR.uplugin" -Raw|ConvertFrom-Json).VersionName -ne '6.0.0'){throw 'Conflict with existing SDK'}
}
Add-Type -AssemblyName System.IO.Compression.FileSystem
$archiveFile=[IO.Compression.ZipFile]::OpenRead((Resolve-Path -LiteralPath $Archive).Path)
$count=0
try {
 foreach($entry in $archiveFile.Entries){
  if($entry.FullName -notmatch '^[^/]+/UE_5\.7/Plugins/PICOOpenXR/(.+)$'){continue}
  $name=$Matches[1]
  if(!$entry.Name -or $name -match '^(Binaries|Intermediate|Saved)/'){continue}
  $file=[IO.Path]::GetFullPath((Join-Path $dest $name))
  if(!$file.StartsWith($dest+[IO.Path]::DirectorySeparatorChar,[System.StringComparison]::OrdinalIgnoreCase)){throw 'Invalid archive entry'}
  [void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($file))
  if(Test-Path -LiteralPath $file){
    if($name -eq 'Source/PICOOpenXRHMD/Private/PICO_HMD.cpp' -and (Get-FileHash -Algorithm SHA256 -LiteralPath $file).Hash -eq '5A8EDD8D8CCF2E43971A096CFA7CFA5920E6E3AD0D2F4685964C8ACAD3C03980'){++$count;continue}
    $sha=[Security.Cryptography.SHA256]::Create()
    $src=$entry.Open()
    try{$original=[BitConverter]::ToString($sha.ComputeHash($src)).Replace('-','')}finally{$src.Dispose();$sha.Dispose()}
    if($original -ne (Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash){throw "Conflict at $name"}
  }else{[IO.Compression.ZipFileExtensions]::ExtractToFile($entry,$file,$false)}
  ++$count
 }
}finally{$archiveFile.Dispose()}
if($count -lt 220 -or !(Test-Path -LiteralPath "$dest/Source/ThirdParty/PICOOpenXRLoader/libs/arm64-v8a/libopenxr_loader_pico.so")){throw 'Incomplete SDK'}
& "$PSScriptRoot/NeoFormat30.ps1" -PluginDir $dest
"Official PICOOpenXR 6.0.0 for UE 5.7. Verified and restored $count files."
