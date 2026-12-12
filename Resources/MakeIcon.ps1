# Draws the Northlight app icon (northern lights over a dark ridge, in the UI's colours) and writes
#   Resources\Northlight.ico   all sizes Windows uses (16-256 px), built into the standalone .exe
#   docs\icon.png              a 256 px preview
#   Source\GUI\AppIcon.h        a 128 px PNG as C++ data, for the editor header and the standalone title bar
#   docs\social.png            the GitHub social preview (1280 x 640): upload it by hand in the repo's settings
# Run from the repository root:  powershell -ExecutionPolicy Bypass -File Resources\MakeIcon.ps1

Add-Type -AssemblyName System.Drawing
$ErrorActionPreference = 'Stop'

$root = Split-Path -Parent $PSScriptRoot
$size = 512   # drawn large, then scaled down for each icon size
$script:rayRandom = New-Object System.Random 3

function New-Colour ([int] $a, [string] $hex)
{
    $c = [System.Drawing.ColorTranslator]::FromHtml($hex)
    return [System.Drawing.Color]::FromArgb($a, $c.R, $c.G, $c.B)
}

function New-RoundedRect ([float] $x, [float] $y, [float] $w, [float] $h, [float] $r)
{
    $p = New-Object System.Drawing.Drawing2D.GraphicsPath
    $d = 2 * $r
    $p.AddArc($x, $y, $d, $d, 180, 90)
    $p.AddArc($x + $w - $d, $y, $d, $d, 270, 90)
    $p.AddArc($x + $w - $d, $y + $h - $d, $d, $d, 0, 90)
    $p.AddArc($x, $y + $h - $d, $d, $d, 90, 90)
    $p.CloseFigure()
    return $p
}

# One curtain of light: for every column, a vertical streak that is brightest at its lower edge (a wavy line)
# and fades out upwards, like an aurora's rays
function Draw-Aurora ($g, [string] $hex, [float] $baseY, [float] $wave, [float] $freq, [float] $phase,
                      [float] $height, [int] $alpha)
{
    for ($x = 0; $x -lt $size; $x += 2)
    {
        $bottom = $baseY + $wave * [Math]::Sin($x * $freq + $phase) + 0.4 * $wave * [Math]::Sin($x * $freq * 2.7 + $phase * 1.3)
        $h      = $height * (0.75 + 0.25 * [Math]::Sin($x * $freq * 1.9 + $phase))   # uneven ray lengths
        $top    = $bottom - $h
        # Rays: the brightness varies from column to column, so the curtain shows thin vertical streaks
        $ray    = 0.35 + 0.65 * [Math]::Pow([Math]::Abs([Math]::Sin($x * 0.07 + $phase * 5)), 0.6) * (0.6 + 0.4 * $script:rayRandom.NextDouble())
        $a      = [int] ($alpha * $ray)
        $rect   = New-Object System.Drawing.RectangleF ($x, $top, 2, ($h + 1))
        $brush  = New-Object System.Drawing.Drawing2D.LinearGradientBrush ($rect, (New-Colour 0 $hex), (New-Colour $a $hex),
                                                                           [System.Drawing.Drawing2D.LinearGradientMode]::Vertical)
        $g.FillRectangle($brush, $rect)
        $brush.Dispose()
    }
}

$bitmap = New-Object System.Drawing.Bitmap ($size, $size, [System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
$g = [System.Drawing.Graphics]::FromImage($bitmap)
$g.SmoothingMode     = [System.Drawing.Drawing2D.SmoothingMode]::AntiAlias
$g.CompositingQuality = [System.Drawing.Drawing2D.CompositingQuality]::HighQuality
$g.Clear([System.Drawing.Color]::Transparent)

# Rounded tile: night sky, a little lighter towards the horizon
$margin = 16
$tile = New-RoundedRect $margin $margin ($size - 2 * $margin) ($size - 2 * $margin) 96
$sky  = New-Object System.Drawing.Drawing2D.LinearGradientBrush ((New-Object System.Drawing.Rectangle 0, 0, $size, $size),
                                                                   (New-Colour 255 '#0b0d13'), (New-Colour 255 '#1a2233'),
                                                                   [System.Drawing.Drawing2D.LinearGradientMode]::Vertical)
$g.FillPath($sky, $tile)
$g.SetClip($tile)

# Stars
$random = New-Object System.Random 7
for ($i = 0; $i -lt 40; $i++)
{
    $sx = $random.Next($margin, $size - $margin)
    $sy = $random.Next($margin, [int] ($size * 0.55))
    $r  = 1.5 + 2.5 * $random.NextDouble()
    $g.FillEllipse((New-Object System.Drawing.SolidBrush (New-Colour ([int] (90 + 120 * $random.NextDouble())) '#ffffff')),
                    [float] ($sx - $r), [float] ($sy - $r), [float] (2 * $r), [float] (2 * $r))
}

# Three curtains: violet high and faint, green in the middle, the UI's cyan brightest and lowest
Draw-Aurora $g '#9b7bff' 240 26 0.016 2.0 150 120
Draw-Aurora $g '#5ef2a0' 290 30 0.013 0.4 170 200
Draw-Aurora $g '#3ec8e0' 345 34 0.011 3.4 190 255

# A soft glow along the cyan curtain's lower edge
for ($x = 0; $x -lt $size; $x += 2)
{
    $bottom = 345 + 34 * [Math]::Sin($x * 0.011 + 3.4) + 13.6 * [Math]::Sin($x * 0.011 * 2.7 + 3.4 * 1.3)
    $g.FillEllipse((New-Object System.Drawing.SolidBrush (New-Colour 40 '#c8f6ff')), [float] ($x - 6), [float] ($bottom - 6), 12, 12)
}

# Dark ridge along the bottom
$ridge = New-Object System.Drawing.Drawing2D.GraphicsPath
$points = @()
for ($x = 0; $x -le $size; $x += 8)
{
    $y = 430 - 38 * [Math]::Exp(-[Math]::Pow(($x - 150) / 70.0, 2)) - 26 * [Math]::Exp(-[Math]::Pow(($x - 370) / 90.0, 2))
    $points += New-Object System.Drawing.PointF ($x, $y)
}
$points += New-Object System.Drawing.PointF ($size, $size)
$points += New-Object System.Drawing.PointF (0, $size)
$ridge.AddPolygon([System.Drawing.PointF[]] $points)
$g.FillPath((New-Object System.Drawing.SolidBrush (New-Colour 255 '#07080c')), $ridge)

$g.ResetClip()
$g.DrawPath((New-Object System.Drawing.Pen ((New-Colour 90 '#3ec8e0'), 4)), $tile)
$g.Dispose()

# Each icon size, scaled down from the large drawing, as PNG data
function Get-PngBytes ([int] $px)
{
    $small = New-Object System.Drawing.Bitmap ($px, $px, [System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
    $sg = [System.Drawing.Graphics]::FromImage($small)
    $sg.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
    $sg.PixelOffsetMode   = [System.Drawing.Drawing2D.PixelOffsetMode]::HighQuality
    $sg.DrawImage($bitmap, 0, 0, $px, $px)
    $sg.Dispose()
    $stream = New-Object System.IO.MemoryStream
    $small.Save($stream, [System.Drawing.Imaging.ImageFormat]::Png)
    $small.Dispose()
    return ,$stream.ToArray()
}

# .ico: a header, one 16-byte entry per size, then the PNG data of each
$sizes  = 16, 20, 24, 32, 40, 48, 64, 128, 256
$images = @($sizes | ForEach-Object { ,(Get-PngBytes $_) })
$file   = New-Object System.IO.MemoryStream
$w      = New-Object System.IO.BinaryWriter ($file)
$w.Write([UInt16] 0); $w.Write([UInt16] 1); $w.Write([UInt16] $sizes.Count)
$offset = 6 + 16 * $sizes.Count
for ($i = 0; $i -lt $sizes.Count; $i++)
{
    $px = $sizes[$i] % 256   # 0 means 256
    $w.Write([byte] $px); $w.Write([byte] $px); $w.Write([byte] 0); $w.Write([byte] 0)
    $w.Write([UInt16] 1); $w.Write([UInt16] 32)
    $w.Write([UInt32] $images[$i].Length); $w.Write([UInt32] $offset)
    $offset += $images[$i].Length
}
foreach ($bytes in $images) { $w.Write([byte[]] $bytes) }
$w.Flush()
[System.IO.File]::WriteAllBytes((Join-Path $root 'Resources\Northlight.ico'), $file.ToArray())
[System.IO.File]::WriteAllBytes((Join-Path $root 'docs\icon.png'), (Get-PngBytes 256))

# The same picture for the editor, as a C++ byte array (no binary resources in this project)
$png = Get-PngBytes 128
$lines = for ($i = 0; $i -lt $png.Length; $i += 24)
{
    '        ' + (($png[$i..([Math]::Min($i + 23, $png.Length - 1))] | ForEach-Object { '0x{0:x2}' -f $_ }) -join ', ') + ','
}
$header = @(
    '#pragma once'
    ''
    '// The app icon as a 128 px PNG, for the editor header and the standalone window''s title bar.'
    '// Generated by Resources\MakeIcon.ps1: change the drawing there and run it again, don''t edit this file.'
    'namespace AppIcon'
    '{'
    '    inline constexpr unsigned char png[] ='
    '    {'
) + $lines + @(
    '    };'
    '}'
)
[System.IO.File]::WriteAllText((Join-Path $root 'Source\GUI\AppIcon.h'), (($header -join "`r`n") + "`r`n"))

# Social preview for GitHub (1280 x 640, the size GitHub recommends): the icon on the left, name and
# description on the right, on the icon's night sky. Upload it under Settings > General > Social preview.
$cardW = 1280
$cardH = 640
$card = New-Object System.Drawing.Bitmap ($cardW, $cardH, [System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
$cg = [System.Drawing.Graphics]::FromImage($card)
$cg.SmoothingMode     = [System.Drawing.Drawing2D.SmoothingMode]::AntiAlias
$cg.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
$cg.TextRenderingHint = [System.Drawing.Text.TextRenderingHint]::AntiAliasGridFit

$cardSky = New-Object System.Drawing.Drawing2D.LinearGradientBrush ((New-Object System.Drawing.Rectangle 0, 0, $cardW, $cardH),
                                                                      (New-Colour 255 '#0b0d13'), (New-Colour 255 '#1a2233'),
                                                                      [System.Drawing.Drawing2D.LinearGradientMode]::Vertical)
$cg.FillRectangle($cardSky, 0, 0, $cardW, $cardH)

# Faint stars across the card
$cardRandom = New-Object System.Random 11
for ($i = 0; $i -lt 90; $i++)
{
    $sx = $cardRandom.Next(0, $cardW)
    $sy = $cardRandom.Next(0, $cardH)
    $r  = 1.0 + 1.8 * $cardRandom.NextDouble()
    $cg.FillEllipse((New-Object System.Drawing.SolidBrush (New-Colour ([int] (40 + 90 * $cardRandom.NextDouble())) '#ffffff')),
                     [float] ($sx - $r), [float] ($sy - $r), [float] (2 * $r), [float] (2 * $r))
}

# Soft cyan glow behind the icon
$iconSize = 400
$iconX = 110
$iconY = ($cardH - $iconSize) / 2
$glow = New-Object System.Drawing.Drawing2D.GraphicsPath
$glow.AddEllipse([float] ($iconX - 90), [float] ($iconY - 90), [float] ($iconSize + 180), [float] ($iconSize + 180))
$glowBrush = New-Object System.Drawing.Drawing2D.PathGradientBrush ($glow)
$glowBrush.CenterColor    = New-Colour 70 '#3ec8e0'
$glowBrush.SurroundColors = [System.Drawing.Color[]] @((New-Colour 0 '#3ec8e0'))
$cg.FillPath($glowBrush, $glow)

$cg.DrawImage($bitmap, [float] $iconX, [float] $iconY, [float] $iconSize, [float] $iconSize)

# Name, description and platforms
$textX = $iconX + $iconSize + 80
$titleFont = New-Object System.Drawing.Font ('Segoe UI Semibold', 104, [System.Drawing.FontStyle]::Regular, [System.Drawing.GraphicsUnit]::Pixel)
$lineFont  = New-Object System.Drawing.Font ('Segoe UI', 38, [System.Drawing.FontStyle]::Regular, [System.Drawing.GraphicsUnit]::Pixel)
$smallFont = New-Object System.Drawing.Font ('Segoe UI', 30, [System.Drawing.FontStyle]::Regular, [System.Drawing.GraphicsUnit]::Pixel)
$cg.DrawString('Northlight', $titleFont, (New-Object System.Drawing.SolidBrush (New-Colour 255 '#eef2f8')), [float] ($textX - 6), 170)
$cg.DrawString('Polyphonic synthesizer', $lineFont, (New-Object System.Drawing.SolidBrush (New-Colour 255 '#3ec8e0')), [float] $textX, 305)
$dot = "  $([char] 0x00B7)  "   # a middle dot, as a code: Windows PowerShell reads this file as ANSI
$cg.DrawString((('VST3', 'AU', 'Standalone') -join $dot), $smallFont, (New-Object System.Drawing.SolidBrush (New-Colour 255 '#aab4c4')), [float] $textX, 375)
$cg.DrawString((('Windows', 'macOS', 'Linux') -join $dot), $smallFont, (New-Object System.Drawing.SolidBrush (New-Colour 255 '#aab4c4')), [float] $textX, 420)

$cg.Dispose()
$card.Save((Join-Path $root 'docs\social.png'), [System.Drawing.Imaging.ImageFormat]::Png)
$card.Dispose()
$bitmap.Dispose()

"Wrote Resources\Northlight.ico ($($sizes -join ', ') px), docs\icon.png, docs\social.png and Source\GUI\AppIcon.h"
