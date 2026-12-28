# Original hand-authored pixel fixtures/demo assets, no external art dependencies.
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Drawing
$dest=Join-Path $PSScriptRoot '../data/sprites'
New-Item -ItemType Directory -Force $dest | Out-Null
function Canvas([int]$w,[int]$h) {
    $script:bitmap=New-Object System.Drawing.Bitmap($w,$h)
    $script:g=[System.Drawing.Graphics]::FromImage($script:bitmap)
    $script:g.Clear([System.Drawing.Color]::Transparent)
}
function Fill([int]$x,[int]$y,[int]$w,[int]$h,[string]$hex) {
    $brush=New-Object System.Drawing.SolidBrush([System.Drawing.ColorTranslator]::FromHtml($hex))
    $script:g.FillRectangle($brush,$x,$y,$w,$h); $brush.Dispose()
}
function Save([string]$name) {
    $script:bitmap.Save((Join-Path $dest $name),[System.Drawing.Imaging.ImageFormat]::Png)
    $script:g.Dispose(); $script:bitmap.Dispose()
}
Canvas 48 96
for($row=0;$row -lt 4;$row++) {
 for($col=0;$col -lt 3;$col++) {
    $x=$col*16; $y=$row*24
    $left=0; $right=0
    if($col -eq 1) { $left=-1; $right=1 }
    if($col -eq 2) { $left=1; $right=-1 }
    Fill ($x+4) ($y+16) 3 (7+$left) '#24303f'
    Fill ($x+9) ($y+16) 3 (7+$right) '#24303f'
    Fill ($x+3) ($y+21+$left) 4 2 '#121c29'
    Fill ($x+9) ($y+21+$right) 4 2 '#121c29'
    Fill ($x+3) ($y+9) 10 9 '#6d9195'
    Fill ($x+2) ($y+10) 2 7 '#496b77'
    Fill ($x+12) ($y+10) 2 7 '#496b77'
    Fill ($x+4) ($y+2) 8 8 '#dec09c'
    Fill ($x+4) ($y+1) 8 3 '#342d34'
    Fill ($x+3) ($y+3) 2 3 '#342d34'
    if($row -eq 3) { Fill ($x+4) ($y+3) 8 6 '#342d34'; Fill ($x+5) ($y+11) 6 1 '#91b6ae' }
    if($row -eq 0) { Fill ($x+5) ($y+6) 1 1 '#1d2633'; Fill ($x+10) ($y+6) 1 1 '#1d2633'; Fill ($x+7) ($y+10) 2 7 '#c5a16e' }
    if($row -eq 1) { Fill ($x+3) ($y+6) 2 2 '#dec09c'; Fill ($x+4) ($y+5) 1 1 '#1d2633' }
    if($row -eq 2) { Fill ($x+11) ($y+6) 2 2 '#dec09c'; Fill ($x+11) ($y+5) 1 1 '#1d2633' }
 }
}
Save 'character.png'
Canvas 90 60
Fill 3 30 7 30 '#302e32'; Fill 80 30 7 30 '#302e32'
Fill 0 0 90 36 '#303541'; Fill 2 2 86 27 '#ad9876'; Fill 2 29 86 7 '#635440'
Fill 8 37 20 20 '#655f56'; Fill 11 40 14 2 '#baa782'; Fill 15 45 5 2 '#302e32'
Fill 45 5 20 14 '#ded9bd'; Fill 48 8 12 1 '#66757d'; Fill 48 11 9 1 '#66757d'
Fill 12 4 19 13 '#25333b'; Fill 14 6 15 9 '#63817e'; Fill 19 17 5 4 '#303541'
Save 'desk.png'
Canvas 45 75
Fill 0 0 45 75 '#2c303a'; Fill 2 2 41 71 '#706a60'; Fill 4 4 37 3 '#b2a58a'
foreach($y in @(10,29,48)) { Fill 4 $y 37 17 '#555a5a'; Fill 16 ($y+6) 13 3 '#b2a58a'; Fill 20 ($y+7) 5 1 '#303541' }
Fill 4 68 37 4 '#45484b'
Save 'cabinet.png'
Canvas 35 65
Fill 0 0 35 65 '#222d34'; Fill 2 2 31 63 '#6c847c'; Fill 5 5 25 59 '#3e5a58'
Fill 9 10 17 21 '#1f3038'; Fill 11 12 13 17 '#90ada1'; Fill 24 39 3 3 '#d4ae6f'
Fill 7 62 21 3 '#273b40'
Save 'door.png'
# Small alpha fixture: opaque red, transparent, half-alpha blue, opaque green.
Canvas 2 2
$script:bitmap.SetPixel(0,0,[System.Drawing.Color]::FromArgb(255,255,0,0))
$script:bitmap.SetPixel(1,0,[System.Drawing.Color]::FromArgb(0,0,0,0))
$script:bitmap.SetPixel(0,1,[System.Drawing.Color]::FromArgb(128,0,0,255))
$script:bitmap.SetPixel(1,1,[System.Drawing.Color]::FromArgb(255,0,255,0))
Save 'alpha.png'
