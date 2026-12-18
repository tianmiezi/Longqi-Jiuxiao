# Run the actual desktop SM6 game photo mode in a separate working copy.
# Angles in the existing PC survey prefixed iso_sand_ explicitly hid Habitat.
# Reuse the lens positions, with plain names, so all layers render here.
[CmdletBinding()]
param([string]$Tag='Witness21',[string]$Desktop='E:\Dailywork\WildCape',[string]$Dvr='E:\DVR',[switch]$StageOnly)
$ErrorActionPreference='Stop'
if($Tag -notmatch '^[A-Za-z0-9]+$'){throw 'Use a plain tag'}
$w=(Resolve-Path "$PSScriptRoot\..\..").Path
$base="$w\Analysis\$Tag"
$work="$w\Trace\Desktop-$Tag"
$homePC="$work\Saved\Survey"
$source=(Resolve-Path $Desktop).Path
if($work -like "$source\*" -or $w -eq $source -or !$work.StartsWith("$w\Trace\")){throw 'Use an isolated project'}
foreach($location in $base,$work,"$work\Binaries","$work\Binaries\Win64","$work\Saved",$homePC,"$w\Cache\WindowsSurvey"){
    [void][IO.Directory]::CreateDirectory($location)
    if((Get-Item -LiteralPath $location).LinkType){throw "Unexpected link $location"}
}
$names='cove3','tide2','fen2','cold2','lake0','rill2','hot4','garden5'
$spec=Get-Content -LiteralPath "$source\Saved\Survey\Angles.txt" -Encoding utf8
$angles=@(foreach($id in $names){
    $orig=@($spec|Where-Object {$_ -like "iso_sand_$id *"})
    if($orig.Length -ne 1){throw "Unknown PC camera $id"}
    $orig[0].Replace("iso_sand_$id","full_$id")
})
$angles+=@(Get-Content -LiteralPath "$PSScriptRoot\IslandViews.txt" -Encoding utf8 |Where-Object {$_} |ForEach-Object {"full_$_"})
if($angles.Count -ne 20 -or @($angles|Where-Object {$_ -notmatch '^full_[a-z0-9]+ [0-9] [-.0-9]+ [-.0-9]+ [-.0-9]+w [-0-9]+ [-0-9]+ [0-9]+$'}).Count){throw 'Recheck PC survey angles'}
if($StageOnly){
    if((Get-PSDrive -Name ([IO.Path]::GetPathRoot($work).Substring(0,1))).Free -lt 20GB){throw 'Check local staging capacity'}
    foreach($tree in 'Config','Content'){
        if((Test-Path "$work\$tree") -and (Get-Item "$work\$tree").LinkType){throw 'No linked projects'}
        $dir="$source\$tree"
        & robocopy.exe $dir "$work\$tree" /E /XJ /R:1 /W:1 /NP /NFL /NDL /COPY:DAT | Out-Null
        if($LASTEXITCODE -gt 7){throw "Staging error $tree"}
        $left=Get-ChildItem -LiteralPath $dir -File -Recurse
        foreach($a in $left){
            $dest=(Get-Item -LiteralPath ($work+'\'+$a.FullName.Substring($source.Length+1)))
            if($dest.Length -ne $a.Length -or $dest.LastWriteTimeUtc -ne $a.LastWriteTimeUtc){throw "Input mismatch $dest"}
        }
        if($left.Count -ne @(Get-ChildItem "$work\$tree" -File -Recurse).Count){throw 'Unexpected test assets'}
        "Staged $tree $($left.Count)"
    }
    $ref=@('WildCape.uproject','Binaries\Win64\UnrealEditor-WildCape.dll','Binaries\Win64\UnrealEditor.modules','Binaries\Win64\tbb12.dll','Binaries\Win64\tbbmalloc.dll')
    $checks=foreach($file in $ref){
        Copy-Item -LiteralPath "$source\$file" -Destination "$work\$file" -Force
        $s=(Get-FileHash -LiteralPath "$source\$file").Hash
        if($s -ne (Get-FileHash -LiteralPath "$work\$file").Hash){throw $file}
        [pscustomobject]@{file=$file;sha256=$s}
    }
    $checks|Export-Csv -LiteralPath "$base\Desktop.csv" -Encoding utf8NoBOM
    $angles|Set-Content -LiteralPath "$homePC\Angles.txt" -Encoding utf8NoBOM
    Copy-Item -LiteralPath "$homePC\Angles.txt" -Destination "$base\Angles.txt" -Force
    $global:LASTEXITCODE=0
    return
}
$ue="$Dvr\UE57\Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
$log="$base\Desktop.log"
foreach($item in (Import-Csv "$base\Desktop.csv")){
   if($item.sha256 -ne (Get-FileHash -LiteralPath "$work\$($item.file)").Hash){throw 'Staged binary mismatch'}
}
if(Compare-Object (Get-Content "$homePC\Angles.txt") $angles -SyncWindow 0){throw 'Invalid poses'}
if(Test-Path -LiteralPath "$base\DesktopFrames"){throw 'Use another label for a second capture'}
$env:TEMP=$env:TMP="$w\Cache\Temp"
[Environment]::SetEnvironmentVariable('UE-LocalDataCachePath',"$w\Cache\WindowsSurvey",'Process')
$cmd=@("$work\WildCape.uproject",'-game','-Longqi','-ddc=InstalledNoZenLocalFallback','-corelimit=9','-RenderOffscreen','-unattended','-NoSplash','-NoP4','-Windowed','-ForceRes','-ResX=1600','-ResY=900','-NoSound','-NoScreenMessages','-usefixedtimestep','-fps=30','-NoVSync','-NoPause','-NoLiveCoding','-NoCrashDialog',"-abslog=$log",'-FrameStudy','-FrameLaps=1','-IslandSurvey','-Warmup=110','-d3d12','-ini:Engine:[SystemSettings]:r.ShaderCompiler.JobCacheDDC=0')
$proc=Start-Process -FilePath $ue -ArgumentList $cmd -PassThru -WindowStyle Hidden
$proc.WaitForExit()
if($proc.ExitCode -ne 0){throw "Desktop UE process $($proc.ExitCode) see $log"}
if(!(Select-String -Path $log -Pattern 'shaderplatform="PCD3D_SM6"' -Quiet) -or !(Select-String -Path $log -Pattern 'ISLE_DONE count=20 fail=0' -Quiet)){throw "Missing SM6 captures $log"}
if((Select-String -Path $log -Pattern 'ISLE_SHOT name=full_'|Measure-Object).Count -ne 20){throw 'Missing pose'}
$keep="$base\DesktopFrames"
[void][IO.Directory]::CreateDirectory($keep)
foreach($line in $angles){
   $file=($line -split ' ')[0]+'.png'
   Copy-Item -LiteralPath "$homePC\$file" -Destination "$keep\$file"
}
"Finished independent SM6 set of $($angles.Count) frames."
