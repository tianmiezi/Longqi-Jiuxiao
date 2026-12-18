# New full-detail mobile viewpoints matched to the isolated SM6 survey.
[CmdletBinding()]
param([string]$Tag='Witness21',[switch]$Resume,[switch]$Review)
$ErrorActionPreference='Stop'
if($Tag -notmatch '^[a-zA-Z0-9]+$'){throw 'Check label'}
$w=(Resolve-Path "$PSScriptRoot\..\..").Path
$base="$w\Analysis\$Tag"
$pcFile="$base\Desktop.log"
if(!(Select-String -Path $pcFile -Pattern 'ISLE_DONE count=20 fail=0' -Quiet)){throw 'Complete PC survey first'}
$angles=Get-Content "$base\Angles.txt" -Encoding utf8
if($angles.Count -ne 20){throw 'Incomplete views'}
$entries=@()
$pcShot=@{}
Select-String -LiteralPath $pcFile -Pattern 'ISLE_SHOT name=full_'|ForEach-Object {
   if($_.Line -notmatch 'ISLE_SHOT name=full_([a-z0-9]+) t=0 x=([-.0-9]+) y=([-.0-9]+) z=([-.0-9]+) bottom=([-.0-9]+) water=([-.0-9]+) wet=(\d+)'){throw 'Invalid PC pose'}
   $pcShot[$Matches[1]]=@([double]$Matches[2],[double]$Matches[3],[double]$Matches[4],[double]$Matches[5],[double]$Matches[6],[int]$Matches[7])
}
if($pcShot.Count -ne 20){throw 'Wrong PC shot count'}
foreach($line in $angles){
   $fields=$line -split '\s+'
   if($fields.Count -ne 8 -or $fields[0] -notmatch '^full_([a-z0-9]+)$'){throw "Unknown view $line"}
   $key=$Matches[1]
   $name=$Tag+$key
   $pc=$pcShot[$key]
   if($fields[4] -notmatch '^([-.0-9]+)w$'){throw "Missing datum $line"}
   $height=[double]$Matches[1]
   $view="$($fields[2]),$($fields[3]),$height,$($fields[5])"
   $folder="$w\Runs\$name"
   $log="$folder\Flight.log"
   $pcImage="$base\DesktopFrames\full_$key.png"
   $spaceImage="$folder\Saved\XRProof\$($name)_0166.png"
   $good=(Test-Path $log) -and (Test-Path $spaceImage) -and (Select-String -Path $log -Pattern 'XR_DONE.*failed=0' -Quiet)
   if(!$Review -and !($Resume -and $good)){
       & "$PSScriptRoot\Flight.ps1" -Tag $name -StudyField ([int]$fields[7]) -Place $view -Look ([int]$fields[6]) -Hold -Site 1 -Views -Neutral -Mono -Shots -Grade 0 -Hz 45 -Frames 178 -Width 1600 -Height 900
   }
   $proof=(Select-String -Path $log -SimpleMatch 'SPACE_COMPARE f=166 ' |Select-Object -First 1).Line
   if($proof -notmatch 'xyz=([0-9.-]+),([0-9.-]+),([0-9.-]+) datum=([0-9.-]+) yaw=([0-9.-]+) pitch=([0-9.-]+) fov=([0-9.-]+) err=([0-9.]+)'){throw "Missing pose $name"}
   $datum=[double]$Matches[4]
   $actual=@([double]$Matches[1],[double]$Matches[2],([double]$Matches[3]-$datum),[double]$Matches[5],[double]$Matches[6],[double]$Matches[7])
   if([double]$Matches[8] -gt .001){throw "Mismatched eye $name"}
   $expected=@([double]$fields[2],[double]$fields[3],$height,[double]$fields[5],[double]$fields[6],[double]$fields[7])
   for($i=0;$i -lt 6;++$i){
       $err=$actual[$i]-$expected[$i]
       if($i -eq 3){$err=[math]::IEEERemainder($err,360)}
       if([math]::Abs($err) -gt .005){throw "Mismatch $key component $i by $err"}
   }
   if([math]::Abs($pc[0]-$expected[0]) -gt .055 -or [math]::Abs($pc[1]-$expected[1]) -gt .055 -or [math]::Abs($pc[2]-$pc[4]-$height) -gt .015){throw "Check PC pose $name $pc"}
   $opt=Get-Content "$folder\Args.txt"
   foreach($flag in '-XRNoSkin','-SpaceStudy','-XRStress22=0','-XRHold22','-ResX=1600','-ResY=900','-featureleveles31'){
       if($flag -notin $opt){throw "Unexpected mobile arguments $flag"}
   }
   $entries+=[pscustomobject][ordered]@{
       id=$key;tag=$name;x=$expected[0];y=$expected[1];height=$height;pc_datum=$pc[4];space_datum=$datum;pc_bed=$pc[3];pc_submerged=$pc[5];
       yaw=$expected[3];pitch=$expected[4];fov=$expected[5];pc_light=$fields[1];pc_sha=(Get-FileHash $pcImage).Hash;mobile_sha=(Get-FileHash $spaceImage).Hash
   }
   "Matched $name"
}
$entries|Export-Csv "$base\MatchedScenes.csv" -Encoding utf8NoBOM
