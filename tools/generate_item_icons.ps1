# Ozgun piksel ikonlari. Kaynak PNG'ler seffaf, UI en/boy oranini korur.
Add-Type -AssemblyName System.Drawing
$root = Join-Path $PSScriptRoot '../data/icons'
New-Item -ItemType Directory -Force $root | Out-Null
foreach ($name in @('key','battery','note')) {
    $bmp = New-Object System.Drawing.Bitmap 32,32
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    $g.Clear([System.Drawing.Color]::Transparent)
    $gold = New-Object System.Drawing.SolidBrush ([System.Drawing.Color]::FromArgb(210,180,115))
    $dark = New-Object System.Drawing.SolidBrush ([System.Drawing.Color]::FromArgb(67,79,86))
    $paper = New-Object System.Drawing.SolidBrush ([System.Drawing.Color]::FromArgb(220,215,198))
    if ($name -eq 'key') {
        $g.FillRectangle($gold,3,7,12,12); $g.FillRectangle($dark,6,10,6,6)
        $g.FillRectangle($gold,14,11,15,4); $g.FillRectangle($gold,23,14,4,6)
    } elseif ($name -eq 'battery') {
        $g.FillRectangle($dark,9,5,14,24); $g.FillRectangle($paper,13,2,6,3)
        $g.FillRectangle($gold,11,16,10,11); $g.FillRectangle($paper,15,8,2,6)
        $g.FillRectangle($paper,13,10,6,2)
    } else {
        $g.FillRectangle($paper,7,3,19,26)
        foreach ($y in @(9,14,19,24)) { $g.FillRectangle($dark,10,$y,12,2) }
    }
    $bmp.Save((Join-Path $root "$name.png"),[System.Drawing.Imaging.ImageFormat]::Png)
    $gold.Dispose(); $dark.Dispose(); $paper.Dispose(); $g.Dispose(); $bmp.Dispose()
}
