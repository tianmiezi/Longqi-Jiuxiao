param([string]$Tag='Paint',[switch]$Old,[int]$Grade=2,[string]$Only='Peak,Lake,Ice,Sea,Reef,Cavern,Marsh,Spring,Sky')
$ErrorActionPreference='Stop'
$dir=(Get-Item -LiteralPath "$PSScriptRoot\..").FullName
if($Old){$dir=(Resolve-Path "$dir\..\Reference").Path}
foreach($q in @(@(0,'Peak',-14,-8),@(1,'Lake',-7,0),@(2,'Ice',-11,23),@(4,'Sea',-8,0),@(10,'Reef',-15,-19),@(9,'Cavern',-4,0),@(7,'Marsh',-12,-39),@(8,'Spring',-22,4),@(5,'Sky',-36,16),@(3,'Valley',-8,0),@(11,'Grove',-12,4))){
 if($q[1] -notin $Only.Split(',')){continue}
 & "$PSScriptRoot\Flight.ps1" -Source $dir -Tag ($Tag+$q[1]) -Mono -Grade $Grade -Frames 428 -Width 1600 -Height 900 -Hz 36 -Site $q[0] -Views -Look $q[2] -Side $q[3] -Shots
}
