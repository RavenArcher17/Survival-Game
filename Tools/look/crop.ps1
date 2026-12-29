# crop.ps1 <out> <scale> "file,x,y,w,h;..." : pieces of pictures side by side, enlarged; prints each piece's mean and brightest colour
param([string]$OutFile, [double]$Scale, [string]$Pieces)
Add-Type -AssemblyName System.Drawing
$bm = New-Object System.Collections.ArrayList; $tw = 0; $th = 0
foreach ($p in $Pieces.Split(';')) {
	$f = $p.Split(','); $img = New-Object Drawing.Bitmap $f[0]; $px = [int]$f[1]; $py = [int]$f[2]; $pw = [int]$f[3]; $ph = [int]$f[4]
	$dw = [int]($pw * $Scale); $dh = [int]($ph * $Scale); $b = New-Object Drawing.Bitmap $dw, $dh
	$g = [Drawing.Graphics]::FromImage($b); $g.InterpolationMode = 'NearestNeighbor'
	$g.DrawImage($img, (New-Object Drawing.Rectangle 0, 0, $dw, $dh), $px, $py, $pw, $ph, [Drawing.GraphicsUnit]::Pixel); $g.Dispose()
	$r = 0; $gr = 0; $bl = 0; $n = 0; $mx = 0; $mc = ''
	for ($y = $py; $y -lt $py + $ph; $y += 3) { for ($x = $px; $x -lt $px + $pw; $x += 3) { $c = $img.GetPixel($x, $y); $r += $c.R; $gr += $c.G; $bl += $c.B; $n++; if ($c.R + $c.G + $c.B -gt $mx) { $mx = $c.R + $c.G + $c.B; $mc = "$($c.R),$($c.G),$($c.B)" } } }
	"$(Split-Path $f[0] -Leaf) mean $([int]($r/$n)),$([int]($gr/$n)),$([int]($bl/$n)) brightest $mc"
	$img.Dispose(); [void]$bm.Add($b); $tw += $dw + 6; $th = [Math]::Max($th, $dh)
}
$o = New-Object Drawing.Bitmap $tw, $th; $g = [Drawing.Graphics]::FromImage($o); $x = 0
foreach ($b in $bm) { $g.DrawImage($b, $x, 0, $b.Width, $b.Height); $x += $b.Width + 6 }
$g.Dispose(); $o.Save($OutFile)
