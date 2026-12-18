[CmdletBinding()]
param([string]$Tag='Tide',[string]$Only='Hands,Seat,Calm,Turn,ForestMenu,ReefMenu')
$ErrorActionPreference='Stop'
$w=(Resolve-Path "$PSScriptRoot\..\..").Path
foreach($case in $Only.Split(',')){
 $name=$Tag+$case
 $opt=@{Tag=$name;Site=1;Shots=$true;Mono=$true;Width=1280;Height=720;Frames=978;Hz=72}
 switch($case){
   'Spine27' {$opt.Spine27=$true;$opt.Neutral=$true;$opt.Frames=740}
   'Motion27' {$opt.Motion27=$true;$opt.Neutral=$true;$opt.Frames=740}
   'Menu27' {$opt.Menu27=$true;$opt.Neutral=$true;$opt.Frames=411}
   'Seat' {$opt.Seat=$true}
   'Calm' {$opt.Seat=$true;$opt.Calm=$true}
   'Turn' {$opt.Turn=$true;$opt.Neutral=$true;$opt.Frames=1450}
   'StagMenu' {$opt.Animal=13;$opt.Frames=600}
   'WhaleMenu' {$opt.Animal=14;$opt.Frames=600}
   'PodMenu' {$opt.Animal=15;$opt.Frames=600}
   'TurtleMenu' {$opt.Animal=16;$opt.Frames=650}
   'MantaMenu' {$opt.Animal=17;$opt.Frames=650}
   'EgretMenu' {$opt.Animal=18;$opt.Frames=650}
   'EstuaryMenu' {$opt.EstuaryTest=$true;$opt.Frames=495}
   'ForestMenu' {$opt.ForestTest=$true;$opt.Frames=495}
   'ReefMenu' {$opt.Sites=$true;$opt.Frames=495}
   'Hands' {$opt.Hands=$true;$opt.Neutral=$true;$opt.Frames=849}
   default {throw "No test $case"}
 }
 & "$PSScriptRoot\Flight.ps1" @opt
 $raw=Get-Content "$w\Runs\$name\Flight.log" -Raw
 if($raw -match 'XR_CHECK_FAIL|XR_TRACE26 line=|XR_UNRESOLVED|Fatal error|: Error:'){throw "Inspect ride $name"}
 foreach($hz in 18,24,36,48,72,90,120){
    if($raw -notmatch "XR_HOLD25 hz=$hz .+takeover=1" -or $raw -notmatch "XR_BASIC26 hz=$hz ok=1"){throw "Missing $hz Hz fixture ($name)"}
 }
 if($case -eq 'Hands'){
    foreach($event in 'XR_GLOVE26 glove=','state=ready','state=gripped','state=interrupted','state=release','bound=1','bound=3'){
       if(!$raw.Contains($event)){throw "Did not observe $event"}
    }
 }
 if($opt.Animal -and $raw -notmatch "XR_DEPART stop=$($opt.Animal) "){throw "Wrong wildlife stop from $case"}
 if($case -eq 'EstuaryMenu' -and $raw -notmatch 'XR_DEPART stop=12 '){throw 'New estuary stop not reached'}
 if($case -eq 'ForestMenu'  -and $raw -notmatch 'XR_DEPART stop=11 '){throw 'New woodland stop not reached'}
 if($case -eq 'ReefMenu' -and $raw -notmatch 'XR_DEPART stop=10 '){throw 'Reef stop not reached'}
 "CHECKED $name"
}
