[CmdletBinding()]
param([string]$Tag='Standard',[int]$Site=6,[int]$Frames=17565,[int]$Grade=2,[int]$Hz=72,[int]$Width=2304,[int]$Height=1268,[switch]$Shots,[switch]$Mono,[switch]$Tour,[switch]$Views,[int]$Look=-10,[int]$Side=0,[string]$Dvr='E:\DVR',[string]$Source='',[string]$Place='',[switch]$HideShell,[switch]$Dry,[switch]$Film,[switch]$Seat,[switch]$Turn,[switch]$Column,[switch]$Neutral,[switch]$Match104,[switch]$Hold,[switch]$Calm,[switch]$ExportReef,[switch]$Hands,[switch]$Sites,[switch]$ForestTest,[switch]$FastCores,[switch]$NoDeck,[switch]$Menu27,[switch]$Motion27,[switch]$Spine27,[switch]$Lunar,[switch]$PlanetCheck,[int]$StudyField=0,[int]$SkyTime=-1,[ValidateSet(0,13,14,15,16,17,18)][int]$Animal=0,[switch]$EstuaryTest,[switch]$LegacyIce)
$ErrorActionPreference='Stop'
if(!$Source){$Source=(Get-Item -LiteralPath "$PSScriptRoot\..").FullName}
$w=Split-Path -Parent (Get-Item -LiteralPath "$PSScriptRoot\..").FullName
if($Tag -notmatch '^[A-Za-z0-9_-]+$' -or $Site -lt 0 -or $Site -gt 28){throw 'Bad tag / site'}
$run="$w\Runs\$Tag"
if(Test-Path -LiteralPath $run){throw "Use new run label. Already exists $Tag"}
[void][IO.Directory]::CreateDirectory($run)
$log="$run\Flight.log"
$env:TEMP=$env:TMP="$w\Cache\Temp"
[Environment]::SetEnvironmentVariable('UE-LocalDataCachePath',"$Dvr\DDC",'Process')
[Environment]::SetEnvironmentVariable('UE-ZenDataPath',"$Dvr\Zen",'Process')
$opt=@("$Source\WildCape.uproject",'/Game/XR/XR_World','-game','-featureleveles31','-ddc=InstalledNoZenLocalFallback','-nohmd','-XRStandard','-XRCheck',"-XRTag=$Tag",'-unattended','-noP4','-NoSplash','-NoSound','-NoCrashDialog','-NoLiveCoding','-NoScreenMessages','-windowed','-ForceRes',"-ResX=$Width","-ResY=$Height",'-RenderOffscreen','-d3d12','-XRSurvey',"-XRFrames=$Frames",'-XRDirect',"-XRStress22=$Grade",'-XRBalanced','-UseFixedTimeStep',"-FPS=$Hz","-XRStop=$Site",'-ini:Engine:[SystemSettings]:r.ShaderCompiler.JobCacheDDC=0',"-userdir=$run","-abslog=$log")
if(!$Mono){$opt+='-emulatestereo'}
if($Tour){$opt+=@('-XRRequireRoute','-XRRequireSkim')}
if($Shots -or $Film){$opt+='-XRShots'}
if($Film){$opt+='-XRFilm'}
if($Views){$opt+=@('-XRView21=11','-XRLevelEyes',"-XRLook21=$Look","-XRSide21=$Side")}
if($Hands){$opt+='-XRHandDemo26'}
if($EstuaryTest){$opt+='-XREstuaryTest'}
if($Animal){$opt+="-SpaceAnimal=$Animal"}
if($Sites -or $ForestTest -or $EstuaryTest -or $Animal){$opt+=@('-XRSwitchTest','-XRSitesTest22')}
if($ForestTest){$opt+='-XRForestTest'}
if($Seat){$opt+='-XRSeatTest'}
if($Turn){$opt+='-XRLongTurn21'}
if($Column){$opt+=@('-XRColumn22','-XRHold22')}
if($NoDeck){if(!$Column){throw 'NoDeck requires a controlled altitude column'};$opt+='-SpaceCutCloud'}
if($LegacyIce){$opt+='-SpaceLegacyIce'}
if($Menu27){$opt+='-XRMenu27'}
if($Motion27 -or $Spine27){$opt+='-XRMotion27'}
if($SkyTime -ge 0){$opt+="-XRDayTime27=$SkyTime"}
if($Lunar){$opt+='-XRLunar27'}
if($StudyField -gt 0){$opt+=@('-SpaceStudy',"-StudyField=$StudyField")}
if($PlanetCheck -or $StudyField -gt 0){$opt+='-XRNoSkin'}
if($Spine27){$opt+='-XRSpine27'}
if($ExportReef){$opt+='-XRReefBake'}
if($Hold){$opt+='-XRHold22'}
if($Calm){$opt+='-XRCalm22'}
if($Neutral){$opt+='-XRLevelEyes'}
if($Match104){$opt+='-XRMatch104'}
if($HideShell){$opt+='-QAHideShell'}
if($Dry){$opt+='-XRNoWater'}
if($Place){
 $v=$Place.Split(',')
 if($v.Length -ne 4 -or ($v | Where-Object {$_ -notmatch '^-?[0-9]+([.][0-9]+)?$'})){throw 'Expect x,y,z,yaw in metres and degrees'}
 $opt+=@("-XRAtX21=$($v[0])","-XRAtY21=$($v[1])","-XRAtZ21=$($v[2])","-XRAzim21=$($v[3])")
}
$opt | Set-Content -LiteralPath "$run\Args.txt" -Encoding utf8
$mask=0L
if($FastCores){
   # Isolate timings from other editor runs. Never pause or modify a peer.
   $ready=[Diagnostics.Stopwatch]::StartNew()
   $quiet=0
   $needed=2
   while($quiet -lt $needed){
      $hot=@([Diagnostics.Process]::GetProcessesByName('UnrealEditor-Cmd'))
      $hot+=@([Diagnostics.Process]::GetProcessesByName('qemu-system-x86_64'))
      if($hot.Count -eq 0){$quiet++}else{
         # A group of editor checks often relaunches with a few seconds between.
         # Require one longer quiet period after observing a peer.
         $quiet=0;$needed=14
      }
      if($ready.Elapsed.TotalSeconds -gt 540){throw 'Defer timing until the other UE process or emulator finishes'}
      if($quiet -lt $needed){Start-Sleep -Milliseconds 2300}
   }
   "wall_s,process,pid,cpu_s"|Set-Content -LiteralPath "$run\Overlap.csv"
   $mask=[long](& python -B "$PSScriptRoot\CorePool.py")
   if($LASTEXITCODE -or !$mask){throw 'Check CPU set discovery'}
}
$p=Start-Process -FilePath "$Dvr\UE57\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" -ArgumentList $opt -PassThru -WindowStyle Hidden
if($mask){
   # Set the affinity of this QA child only. Other processes and the APK are unchanged.
   $mask=$mask -band $p.ProcessorAffinity.ToInt64()
   if($mask){$p.ProcessorAffinity=[intptr]$mask}
   "$mask"|Set-Content "$run\Affinity.txt" -Encoding ascii
}
"wall_s,working_mib,private_mib,cpu_s"|Set-Content -LiteralPath "$run\Memory.csv"
$t=[Diagnostics.Stopwatch]::StartNew()
while(!$p.WaitForExit(1200)){
 $p.Refresh()
 if(!$p.HasExited){'{0:F2},{1:F2},{2:F2},{3:F2}' -f $t.Elapsed.TotalSeconds,($p.WorkingSet64/1MB),($p.PrivateMemorySize64/1MB),$p.TotalProcessorTime.TotalSeconds|Add-Content -LiteralPath "$run\Memory.csv"}
 if($FastCores){
   $peers=@([Diagnostics.Process]::GetProcessesByName('UnrealEditor-Cmd'))
   $peers+=@([Diagnostics.Process]::GetProcessesByName('qemu-system-x86_64'))
   foreach($p2 in $peers){
      if($p2.Id -eq $p.Id -or $p2.HasExited){continue}
      '{0:F2},{1},{2},{3:F3}' -f $t.Elapsed.TotalSeconds,$p2.ProcessName,$p2.Id,$p2.TotalProcessorTime.TotalSeconds|Add-Content -LiteralPath "$run\Overlap.csv"
   }
 }
 if($t.Elapsed.TotalSeconds -gt 1000){throw "Check benchmark $Tag owned PID $($p.Id)"}
}
Select-String -LiteralPath $log -Pattern 'XR_READY|XR_CHECK_FAIL|XR_DONE|XR_CSV|Fatal error|Error: |XR_FINISH|XR_BUFFER'|Select-Object -Last 10|ForEach-Object {$_.Line}
if($p.ExitCode -ne 0 -or !(Select-String -LiteralPath $log -Pattern 'XR_DONE.+failed=0' -Quiet) -or (Select-String -LiteralPath $log -Pattern 'Failed to compile Material|Default Material will be used in game|XR_UNRESOLVED|Shader compilation failures are Fatal|[.]ush:\d+:\d+: error:' -Quiet)){throw "Flight $Tag failed $($p.ExitCode)"}
"COMPLETE $Tag $($t.Elapsed.TotalSeconds)"
