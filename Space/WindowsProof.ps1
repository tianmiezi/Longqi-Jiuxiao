# Isolate a Windows cook of the original desktop assets. Do not load the game
# modules or write any files inside the desktop project.
[CmdletBinding()]
param([string]$Tag='S21',[string]$Desktop='E:\Dailywork\WildCape',[string]$Dvr='E:\DVR')
$ErrorActionPreference='Stop'
if($Tag -notmatch '^[a-zA-Z0-9]+$'){throw 'Use a plain measurement tag'}
$w=(Resolve-Path -LiteralPath "$PSScriptRoot\..\..").Path
$base=(Resolve-Path -LiteralPath "$w\Analysis\$Tag").Path
$studio="$base\WindowsProof"
$path="$studio\Content\World"
foreach($dir in $studio,"$studio\Config","$studio\Content",$path){
    [void][IO.Directory]::CreateDirectory($dir)
    if((Get-Item -LiteralPath $dir).LinkType){throw "Linked directory $dir"}
}
$ue="$Dvr\UE57\Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
$uproject="$studio\MaskProof.uproject"
$pc=Get-Content -LiteralPath "$Desktop\WildCape.uproject" -Raw|ConvertFrom-Json
if($pc.EngineAssociation -ne '5.7'){throw 'Recheck UE version'}
if(Test-Path "$Desktop\Config\DefaultDeviceProfiles.ini"){throw 'Recheck the desktop profiles'}
$opt=Get-Content -LiteralPath "$Desktop\Config\DefaultEngine.ini"
if($opt -match 'TextureLODGroups|TextureFormat|TextureEncoding|TextureStreaming|OodleTexture'){throw 'Desktop texture profile now has overrides'}
$format=$opt|Where-Object {$_ -match '^(DefaultGraphicsRHI=|\+D3D12TargetedShaderFormats=)'}
if(!$format){throw 'Check desktop platform'}
Set-Content -LiteralPath $uproject -Value '{"FileVersion":3,"EngineAssociation":"5.7"}' -Encoding utf8NoBOM
Set-Content -LiteralPath "$studio\Config\DefaultEngine.ini" -Value (@('[/Script/WindowsTargetPlatform.WindowsTargetSettings]')+$format) -Encoding utf8NoBOM
$set=@(Import-Csv -LiteralPath "$base\TextureAudit.csv")
if($set.Count -ne 5){throw 'Unexpected texture set'}
$inputs=foreach($t in $set){
    $key=$t.texture
    if($key -notin 'T_FirnThreads','T_Schist','T_Marl','T_SinterGrit','T_Diorite'){throw 'Unrecognized asset'}
    $original=Get-Item -LiteralPath "$Desktop\Content\World\$key.uasset"
    $src=(Get-FileHash -LiteralPath $original.FullName).Hash
    $img=Get-Item -LiteralPath "$Desktop\Saved\Biosphere\$key.png"
    if((Get-FileHash -Algorithm MD5 -LiteralPath $img.FullName).Hash -ne $t.PC_source_md5){throw "Unexpected desktop authoring revision, $key"}
    Copy-Item -LiteralPath $original.FullName -Destination "$path\$key.uasset" -Force
    if((Get-FileHash -LiteralPath "$path\$key.uasset").Hash -ne $src){throw "Copy failure $key"}
    [pscustomobject]@{texture=$key;asset_sha256=$src;original_md5=$t.PC_source_md5;size=$original.Length;modified_utc=$original.LastWriteTimeUtc.ToString('s')}
}
if(@(Get-ChildItem -LiteralPath $path -File).Count -ne 5){throw 'Unexpected inputs in the isolated project'}
$inputs|Export-Csv -LiteralPath "$base\WindowsInputs.csv" -Encoding utf8NoBOM
$env:TEMP=$env:TMP="$w\Cache\Temp"
[Environment]::SetEnvironmentVariable('UE-LocalDataCachePath',"$Dvr\DDC",'Process')
$log="$w\Trace\WindowsProof-$Tag.log"
$list=($inputs|ForEach-Object {"/Game/World/$($_.texture)"}) -join '+'
$cmd=@($uproject,'-run=Cook','-TargetPlatform=Windows',"-MAP=$list",'-CookSinglePackageNoRefs','-CookSkipRequests',
       '-nullrhi','-NoP4','-Unattended','-NoSplash','-NoSound','-NoLiveCoding','-NoCrashDialog','-ddc=InstalledNoZenLocalFallback',
       '-NoZenStore','-CookCultures=en','-NoAssetRegistryCache','-ini:Engine:[SystemSettings]:r.ShaderCompiler.JobCacheDDC=0',"-abslog=$log")
$proc=Start-Process -FilePath $ue -ArgumentList $cmd -PassThru -WindowStyle Hidden
$proc.WaitForExit()
if($proc.ExitCode -ne 0){throw "Desktop reference cook failed ($($proc.ExitCode)), see $log"}
$out="$studio\Saved\Cooked\Windows\MaskProof\Content\World"
foreach($item in $inputs){
   $name=$item.texture
   if((Get-FileHash -LiteralPath "$path\$name.uasset").Hash -ne $item.asset_sha256){throw "Reference asset changed $name"}
   if(!(Test-Path -LiteralPath "$out\$name.uexp")){throw "Missing cooked $name, see $log"}
}
Get-ChildItem -LiteralPath $out -File|ForEach-Object {"$($_.Name) $($_.Length)"}
