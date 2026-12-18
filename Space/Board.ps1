$fs=@{}
function Open-Board([int]$width,[int]$height){
 $script:b=[Drawing.Bitmap]::new($width,$height,[Drawing.Imaging.PixelFormat]::Format24bppRgb)
 $script:g=[Drawing.Graphics]::FromImage($b)
 $g.Clear([Drawing.Color]::FromArgb(14,25,31))
 $g.TextRenderingHint=[Drawing.Text.TextRenderingHint]::AntiAliasGridFit
 $g.InterpolationMode=[Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
 $g.PixelOffsetMode=[Drawing.Drawing2D.PixelOffsetMode]::HighQuality
}
function Draw-Legend([string]$text,[int]$x,[int]$y,[int]$px,[string]$color='#DEF0ED'){
 if(!$fs.ContainsKey($px)){$fs[$px]=[Drawing.Font]::new('Microsoft YaHei UI',[float]$px,[Drawing.FontStyle]::Regular,[Drawing.GraphicsUnit]::Pixel)}
 $ink=[Drawing.SolidBrush]::new([Drawing.ColorTranslator]::FromHtml($color))
 try{
  $m=$g.MeasureString($text,$fs[$px])
  if($x+$m.Width -gt $b.Width -or $y+$m.Height -gt $b.Height){throw "Legend outside frame $text"}
  $g.DrawString($text,$fs[$px],$ink,[float]$x,[float]$y)
 }finally{$ink.Dispose()}
}
function Draw-View([string]$path,[int]$x,[int]$y,[int]$width,[int]$height,[string]$group,[string]$key){
 $im=[Drawing.Bitmap]::new($path)
 try{
   $scale=[Math]::Min($width/$im.Width,$height/$im.Height)
   $cw=[int]($scale*$im.Width)
   $ch=[int]($scale*$im.Height)
   if($cw -lt $width*.97 -or $ch -lt $height*.97){throw "Unexpected aspect at $path"}
   $g.DrawImage($im,[int]($x+($width-$cw)/2),[int]($y+($height-$ch)/2),$cw,$ch)
 }finally{$im.Dispose()}
 $dir=Join-Path "$out\原图" $group
 [void][IO.Directory]::CreateDirectory($dir)
 Copy-Item -LiteralPath $path -Destination "$dir\$key.png" -Force
}
function Save-Board([string]$name){
 $dst=Join-Path $out "$name.jpg"
 $codec=[Drawing.Imaging.ImageCodecInfo]::GetImageEncoders() |Where-Object MimeType -eq 'image/jpeg'
 $opts=[Drawing.Imaging.EncoderParameters]::new(1)
 $opts.Param[0]=[Drawing.Imaging.EncoderParameter]::new([Drawing.Imaging.Encoder]::Quality,[long]94)
 try{$b.Save($dst,$codec,$opts);Write-Output "$name  $($b.Width)x$($b.Height)"}
 finally{$g.Dispose();$b.Dispose();$opts.Dispose()}
}
