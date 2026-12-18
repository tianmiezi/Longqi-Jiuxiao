# Straight cuts, native 1080-square Android output, no colour or exposure changes.
[CmdletBinding()]
param([string]$Tag='S21')
$ErrorActionPreference='Stop'
if($Tag -notmatch '^[A-Za-z0-9_-]+$'){throw 'Bad capture label.'}
$w=(Resolve-Path "$PSScriptRoot\..\..").Path
$dir="$w\Proof\$Tag"
$cuts="$dir\Cuts"
[void][IO.Directory]::CreateDirectory($cuts)
$shots=@(
 @('Tour',.51,5),
 @('Grove',.35,6),
 @('Valley',.45,3),
 @('Stag',.4,5),
 @('Egret',.4,5),
 @('Marsh',.24,4),
 @('Spring',.36,4),
 @('Waterfall',.22,3),
 @('Glacier',.22,5),
 @('Ocean',.49,5),
 @('Tour',29.5,10),
 @('Tour',49.7,4),
 @('Estuary',.36,5),
 @('Reef',.28,6),
 @('Turtle',.35,5),
 @('Manta',.35,5),
 @('Pod',.35,5),
 @('Whale',.41,5),
 @('Tour',55.47,9),
 @('Tour',85,7),
 @('Tour',101,23),
 @('Tour',142,9),
 @('Orbit',.35,5)
)
$plan=@()
$concat=@()
$i=0
$total=0
foreach($shot in $shots){
  $name=$shot[0]; $at=[double]$shot[1]; $length=[int]$shot[2]
  $frames=$length*30
  $inputFile="$dir\$name-record.mp4"
  $info=(& ffprobe -v error -show_entries stream=width,height,duration -select_streams v:0 -of json $inputFile| ConvertFrom-Json).streams[0]
  if($LASTEXITCODE -or $info.width -ne 1080 -or $info.height -ne 1080 -or [double]$info.duration -lt ($at+$length)){throw "Invalid or short input $name"}
  $file=('{0:00}.mp4' -f $i)
  & ffmpeg -nostdin -y -loglevel error -ss $at -threads 2 -i $inputFile -an -vf 'setpts=PTS-STARTPTS,fps=30,setsar=1,format=yuv420p' -frames:v $frames -c:v libx264 -threads 4 -crf 16 -preset veryfast -video_track_timescale 90000 "$cuts\$file"
  if($LASTEXITCODE){throw "Failed cut $i"}
  $count=& ffprobe -v error -select_streams v:0 -show_entries stream=nb_frames -of csv=p=0 "$cuts\$file"
  if([int]$count -ne $frames){throw "Missing pictures in cut $i"}
  $plan+=[PSCustomObject][ordered]@{start=$total;source=$name;offset=$at;duration=$length}
  $concat+="file '$file'"
  $total+=$length
  $i++
}
$concat|Set-Content -LiteralPath "$cuts\list.txt" -Encoding ascii
$dst="$w\Delivery\模拟器景观短片.mp4"
& ffmpeg -nostdin -y -loglevel error -f concat -safe 1 -i "$cuts\list.txt" -an -c:v copy -movflags +faststart $dst
if($LASTEXITCODE){throw 'Concatenation error'}
$meta=(& ffprobe -v error -select_streams v:0 -count_frames -show_entries stream=width,height,nb_read_frames,duration -of json $dst|ConvertFrom-Json).streams[0]
if($LASTEXITCODE -or [int]$meta.nb_read_frames -ne $total*30 -or [Math]::Abs([double]$meta.duration-$total) -gt .05){throw 'Failed decode or unexpected timeline'}
$plan | Export-Csv -LiteralPath "$dir\Edit.csv" -Encoding utf8BOM
$meta|ConvertTo-Json
