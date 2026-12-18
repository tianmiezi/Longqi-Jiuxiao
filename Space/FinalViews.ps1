[CmdletBinding()]
param([string]$Tag='Summit',[switch]$WithReference,[string]$Old='Vista',[switch]$Resume)
$ErrorActionPreference='Stop'
$w=(Resolve-Path "$PSScriptRoot\..\..").Path
$source=(Resolve-Path "$PSScriptRoot\..").Path
$cfg=@(@(0,'Peak',-14,-8),@(1,'Lake',-7,0),@(2,'Ice',-11,23),@(4,'Sea',-8,0),@(10,'Reef',-15,-19),@(9,'Cavern',-4,0),@(7,'Marsh',-12,-39),@(8,'Spring',-22,4),@(5,'Sky',-36,16),@(3,'Valley',-8,0),@(11,'Grove',-12,4),
 @(10,'Open',1,0,'18061,-3447,-15,182'),@(1,'Dive',-8,0,'155,-133,514,-153'),
 @(4,'Light',-25,0,'19022,-3605,19,65'),@(9,'Fall',9,0,'6880,1037,325,165'),
 @(10,'Garden',-3,6,'18047,-3448,-18,179'),@(1,'Cumulus',1,8,'-6775,-7200,5220,44'))
foreach($line in $cfg){
 foreach($ref in @($false,$true)){
   if($ref -and !$WithReference){continue}
   $argsView=@{Site=$line[0];Views=$true;Grade=2;Look=$line[2];Side=$line[3];Frames=428;Shots=$true;Mono=$true;Width=1600;Height=900;Hz=36}
   if($line.Count -eq 5){$argsView.Place=$line[4]}
   if($ref){
      $argsView.Source="$w\Reference104"
      $argsView.Tag=$Old+$line[1]
      if($line[1] -eq 'Grove'){$argsView.Site=1;$argsView.Place='2590,388,650,-89'}
   }else{$argsView.Source=$source;$argsView.Tag=$Tag+$line[1]}
   $dir="$w\Runs\$($argsView.Tag)"
   if($Resume -and (Test-Path "$dir\Flight.log") -and (Select-String -LiteralPath "$dir\Flight.log" -Pattern 'XR_DONE.+failed=0' -Quiet)){continue}
   & "$PSScriptRoot\Flight.ps1" @argsView
 }
}
$label=$Tag+'Column'
if(!$Resume -or !(Test-Path -LiteralPath "$w\Runs\$label\Flight.log")){
    & "$PSScriptRoot\Flight.ps1" -Tag $label -Site 1 -Mono -Shots -Column -Neutral -Grade 2 -Hz 72 -Frames 1007 -Width 1440 -Height 810
}
