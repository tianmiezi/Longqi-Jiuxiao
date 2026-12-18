# Validate actual Vulkan frames and detect UE red warnings in the top band.
# "Red" is a diagnostic for this scene palette. Check the images as well.
[CmdletBinding()]
param([string]$Tag='S21',[switch]$Partial)
$ErrorActionPreference='Stop'
if($Tag -notmatch '^[A-Za-z0-9_-]+$'){throw 'Use a simple QA tag.'}
Add-Type -AssemblyName System.Drawing
$root=(Resolve-Path "$PSScriptRoot\..\..").Path
$src="$root\Proof\$Tag"
$dir="$root\Analysis\$Tag"
[void][IO.Directory]::CreateDirectory($dir)
if(!$Partial){
  $meta=Get-Content "$src\build.json" -Raw|ConvertFrom-Json
  $release=Get-Content "$root\Delivery\release.json" -Raw|ConvertFrom-Json
  if($meta.sha256 -ne $release.sha256 -or $release.sha256 -ne (Get-FileHash -LiteralPath "$root\Delivery\$($release.apk)").Hash){throw 'Mismatched proof and APK.'}
}
$rows=@()
foreach($name in 'Lake','Ocean','Reef','Glacier','Valley','Grove','Estuary','Stag','Whale','Pod','Turtle','Manta','Egret','Marsh','Cavern','Spring','Peak','Orbit','Menu'){
  $png="$src\$name.png"
  if($Partial -and !(Test-Path -LiteralPath $png)){continue}
  $log=Get-Content "$src\$name.log" -Raw
  $b=[Drawing.Bitmap]::new($png)
  try{
    $red=0
    for($i=0;$i -lt 68;$i+=2){
       for($j=[int]($b.Width*.155);$j -lt [int]($b.Width*.67);$j+=2){
          $c=$b.GetPixel($j,$i)
          if($c.R -gt 93 -and $c.G -lt $c.R*.56 -and $c.B -lt $c.R*.57){$red++}
       }
    }
    $row=[PSCustomObject][ordered]@{
      name=$name
      width=$b.Width
      height=$b.Height
      red_samples=$red
      frame_sha256=(Get-FileHash $png -Algorithm SHA256).Hash
      openxr=($log -match 'Initialized OpenXR on Pico XRRuntime')
      eye_1536=($log -match 'XR_VIEWS left=1536x1536 right=1536x1536')
      vulkan=($log -match 'VULKAN_ES3_1_ANDROID')
      multiview=($log -match 'XR_READY .+MV=1')
      texture_pool_1280=($log -match 'Texture pool is 1280 MB')
      streams=($log -match 'XR_WATERS .+valid=1')
      sdk_input=($log.Contains('XR_PROVIDER28 PICOOpenXRInput owns physical controller profiles'))
      mapped=($log.Contains('XR_INPUT pre_session=1 registered=1 values=12 mappings=84'))
      ue_errors=($log -match 'Fatal error|: Error:|Failed to compile Material')
    }
    $rows+=$row
  }finally{$b.Dispose()}
}
$rows | Export-Csv -LiteralPath "$dir\Frames.csv" -Encoding utf8BOM
$rows | Format-Table name,width,height,red_samples,openxr,eye_1536,vulkan,multiview,texture_pool_1280,streams,ue_errors -AutoSize
if(!$Partial -and ($rows.Count -ne 19 -or ($rows|Where-Object {$_.red_samples -gt 16 -or $_.width -lt 1000 -or $_.height -lt 1000 -or !$_.openxr -or !$_.eye_1536 -or !$_.vulkan -or !$_.multiview -or !$_.texture_pool_1280 -or !$_.streams -or !$_.sdk_input -or !$_.mapped -or $_.ue_errors}))){throw 'At least one scene requires review.'}
