# Kodla cizilen kucuk test/ogretim atlaslari; uretim sanati yerine yer tutucudur.
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Drawing
$dest=Join-Path $PSScriptRoot '../data/sprites'
function Fill([int]$x,[int]$y,[int]$w,[int]$h,[string]$hex) {
    $brush=[System.Drawing.SolidBrush]::new([System.Drawing.ColorTranslator]::FromHtml($hex))
    $script:g.FillRectangle($brush,$x,$y,$w,$h); $brush.Dispose()
}
foreach($actor in @('hero','enemy')) {
    $bitmap=[System.Drawing.Bitmap]::new(64,672)
    $script:g=[System.Drawing.Graphics]::FromImage($bitmap)
    $script:g.Clear([System.Drawing.Color]::Transparent)
    $coat=if($actor -eq 'hero') { '#6d9195' } else { '#995c73' }
    for($state=0;$state -lt 7;$state++) {
        for($direction=0;$direction -lt 4;$direction++) {
            for($frame=0;$frame -lt 4;$frame++) {
                $x=$frame*16; $y=($state*4+$direction)*24
                if($state -eq 5 -and $frame -ge 2) {
                    Fill ($x+1) ($y+18) 10 4 $coat
                    Fill ($x+11) ($y+17) 4 5 '#dec09c'
                    Fill ($x+1) ($y+21) 5 2 '#24303f'
                    continue
                }
                $bend=0
                if($state -eq 4 -or $state -eq 6 -or ($state -eq 5 -and $frame -eq 1)) { $bend=4 }
                $step=0
                if($state -eq 1 -or $state -eq 2) { $step=if($frame%2) { 2 } else { -2 } }
                Fill ($x+4) ($y+16) 3 (6+$step) '#24303f'
                Fill ($x+9) ($y+16) 3 (6-$step) '#24303f'
                Fill ($x+3) ($y+9+$bend) 10 (9-$bend) $coat
                Fill ($x+4) ($y+2+$bend) 8 8 '#dec09c'
                Fill ($x+4) ($y+1+$bend) 8 3 '#342d34'
                if($direction -eq 3) { Fill ($x+4) ($y+3+$bend) 8 6 '#342d34' }
                elseif($direction -eq 1) { Fill ($x+4) ($y+6+$bend) 1 1 '#1d2633' }
                elseif($direction -eq 2) { Fill ($x+11) ($y+6+$bend) 1 1 '#1d2633' }
                else { Fill ($x+5) ($y+6+$bend) 1 1 '#1d2633'; Fill ($x+10) ($y+6+$bend) 1 1 '#1d2633' }
                if($state -eq 3) {
                    $arm=if($frame%2) { 3 } else { 0 }
                    Fill $x ($y+10-$arm) 4 3 '#dec09c'
                    Fill ($x+12) ($y+10+$arm) 4 3 '#dec09c'
                } else {
                    Fill ($x+2) ($y+10+$bend) 2 (6-$bend) $coat
                    Fill ($x+12) ($y+10+$bend) 2 (6-$bend) $coat
                }
                if($state -eq 4) { Fill ($x+4) ($y+13) 8 2 '#e2ab62' }
            }
        }
    }
    $bitmap.Save((Join-Path $dest ($actor+'_animag.png')),[System.Drawing.Imaging.ImageFormat]::Png)
    $script:g.Dispose(); $bitmap.Dispose()
}
