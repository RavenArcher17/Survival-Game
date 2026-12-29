# sheet.ps1 <folder> <out.png> <cols> <width of each> [filter]: pictures side by side with their names
param($Dir, $Out, [int]$Cols = 3, [int]$W = 640, $Filter = '*.png')
Add-Type -AssemblyName System.Drawing
$f = @(Get-ChildItem $Dir -Filter $Filter | Sort-Object Name)
$i0 = [Drawing.Image]::FromFile($f[0].FullName); $h = [int]($W * $i0.Height / $i0.Width); $i0.Dispose()
$rows = [Math]::Ceiling($f.Count / $Cols)
$b = New-Object Drawing.Bitmap ($Cols * $W), ($rows * $h); $g = [Drawing.Graphics]::FromImage($b); $g.InterpolationMode = 'HighQualityBicubic'
$font = New-Object Drawing.Font 'Arial', 13
for ($i = 0; $i -lt $f.Count; $i++) {
  $p = [Drawing.Image]::FromFile($f[$i].FullName); $x = ($i % $Cols) * $W; $y = [Math]::Floor($i / $Cols) * $h
  $g.DrawImage($p, $x, $y, $W, $h); $p.Dispose(); $g.FillRectangle([Drawing.Brushes]::Black, $x, $y, 260, 22); $g.DrawString($f[$i].BaseName, $font, [Drawing.Brushes]::Yellow, $x + 2, $y + 1)
}
$b.Save($Out); $g.Dispose(); $b.Dispose()
