# Vyrez ze snimku (na kontrolu detailu): orez.ps1 -In snimek.png -Out vyrez.png -X 400 -Y 300 -W 500 -H 300 [-Zoom 2]
param([string]$In, [string]$Out, [int]$X = 0, [int]$Y = 0, [int]$W = 0, [int]$H = 0, [double]$Zoom = 1)
Add-Type -AssemblyName System.Drawing
$src = [System.Drawing.Image]::FromFile($In)
if ($W -le 0) { $W = $src.Width - $X }
if ($H -le 0) { $H = $src.Height - $Y }
"zdroj: $($src.Width) x $($src.Height)"
$dst = New-Object System.Drawing.Bitmap ([int]($W * $Zoom)), ([int]($H * $Zoom))
$g = [System.Drawing.Graphics]::FromImage($dst)
$g.InterpolationMode = 'HighQualityBicubic'
$g.DrawImage($src, (New-Object System.Drawing.Rectangle 0, 0, $dst.Width, $dst.Height), (New-Object System.Drawing.Rectangle $X, $Y, $W, $H), 'Pixel')
$dst.Save($Out, [System.Drawing.Imaging.ImageFormat]::Png)
$g.Dispose(); $dst.Dispose(); $src.Dispose()
