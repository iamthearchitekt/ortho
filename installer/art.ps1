$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Drawing
$mark=[Drawing.Image]::FromFile("$PSScriptRoot\mark.png")
$art=[Drawing.Bitmap]::new(656,1256,[Drawing.Imaging.PixelFormat]::Format24bppRgb)
$g=[Drawing.Graphics]::FromImage($art)
$g.SmoothingMode='AntiAlias'
$g.InterpolationMode='HighQualityBicubic'
$g.TextRenderingHint='AntiAliasGridFit'
$g.Clear([Drawing.ColorTranslator]::FromHtml('#15191C'))
$ink=[Drawing.SolidBrush]::new([Drawing.ColorTranslator]::FromHtml('#B6CECC'))
$line=[Drawing.Pen]::new([Drawing.ColorTranslator]::FromHtml('#344448'),2)
$g.DrawImage($mark,204,128,248,248)
$style=[Drawing.StringFormat]::new()
$style.Alignment='Center'
function Write-OrthoLabel($s,$y,$sz,$bold){
 $f=[Drawing.Font]::new('Segoe UI',$sz,[Drawing.FontStyle]$bold,[Drawing.GraphicsUnit]::Pixel)
 $g.DrawString($s,$f,$ink,[Drawing.PointF]::new(328,$y),$style)
 $f.Dispose()
}
Write-OrthoLabel 'ORTHO' 395 104 1
Write-OrthoLabel 'F I L M   P R O C E S S O R' 540 25 0
for($i=0;$i -lt 13;$i++){
 $r=304+$i*21
 $g.DrawEllipse($line,(60-$r),(1230-$r),(2*$r),(2*$r))
}
$g.DrawLine([Drawing.Pen]::new($ink,4),85,1076,167,1076)
$g.DrawString('B E T A',[Drawing.Font]::new('Segoe UI',25,[Drawing.FontStyle]::Bold,[Drawing.GraphicsUnit]::Pixel),$ink,83,1098)
$art.Save("$PSScriptRoot\panel.bmp",[Drawing.Imaging.ImageFormat]::Bmp)
$g.Dispose();$art.Dispose();$mark.Dispose()
