#requires -Version 7.0
# Składa gotowe obrazy RGBA bez ponownego skalowania i bez dotykania reszty ekwipunku.
param(
    [Parameter(Mandatory)][string]$InputAtlas,
    [Parameter(Mandatory)][string]$Strip,
    [Parameter(Mandatory)][string]$OutputAtlas,
    [switch]$NoAudio
)
$ErrorActionPreference = 'Stop'
if (!$NoAudio) { throw 'Wymagany parametr -NoAudio.' }
Add-Type -AssemblyName PresentationCore
function Read-LootPixels([string]$Source, [int]$Width, [int]$Height) {
    $stream = [IO.File]::OpenRead((Resolve-Path -LiteralPath $Source).Path)
    try {
        $decoder = [Windows.Media.Imaging.PngBitmapDecoder]::new(
            $stream, [Windows.Media.Imaging.BitmapCreateOptions]::PreservePixelFormat,
            [Windows.Media.Imaging.BitmapCacheOption]::OnLoad)
        $frame = $decoder.Frames[0]
        if ($frame.PixelWidth -ne $Width -or $frame.PixelHeight -ne $Height -or $frame.Format -ne [Windows.Media.PixelFormats]::Bgra32) {
            throw "Nieprawidłowy format lub rozmiar $Source"
        }
        $bytes = [byte[]]::new($Width * $Height * 4)
        $frame.CopyPixels($bytes, $Width * 4, 0)
        return ,$bytes
    } finally { $stream.Dispose() }
}

$atlas = Read-LootPixels $InputAtlas 1024 384
$tiles = Read-LootPixels $Strip 354 354
# Kieł wilka, kieł dzika, nić, kość, kora, odznaka, żądło, pancerz i łuska.
$slots = 4,6,8,10,12,14,19,20,21
for ($n = 0; $n -lt $slots.Count; $n++) {
    $origin = ($n % 3) * 118 + [int][Math]::Floor($n/3) * 118 * 354
    $dest = ($slots[$n] % 8) * 128 + [int][Math]::Floor($slots[$n]/8) * 128 * 1024
    $left = $top = 118
    $right = $bottom = -1
    for ($y=0; $y -lt 118; $y++) {
        for ($x=0; $x -lt 118; $x++) {
            if ($tiles[($origin + $y * 354 + $x) * 4 + 3] -eq 0) { continue }
            $left = [Math]::Min($left, $x)
            $top = [Math]::Min($top, $y)
            $right = [Math]::Max($right, $x)
            $bottom = [Math]::Max($bottom, $y)
        }
    }
    if ($left -eq 0 -or $top -eq 0 -or $right -ge 117 -or $bottom -ge 117 -or $right -lt $left) {
        throw "Pusta lub ucięta ikona $n"
    }
    $width = $right - $left + 1
    $height = $bottom - $top + 1
    $dx = [int][Math]::Floor((128 - $width)/2)
    $dy = [int][Math]::Floor((128 - $height)/2)
    for ($y=0; $y -lt 128; $y++) {
        [Array]::Clear($atlas, ($dest + $y * 1024) * 4, 128 * 4)
    }
    for ($y=0; $y -lt $height; $y++) {
        $src = ($origin + ($top + $y) * 354 + $left) * 4
        $dst = ($dest + ($dy + $y) * 1024 + $dx) * 4
        [Array]::Copy($tiles, $src, $atlas, $dst, $width * 4)
    }
    Write-Output "Pole $($slots[$n])  $width x $height px  margines $dx, $dy"
}
$result = [Windows.Media.Imaging.BitmapSource]::Create(1024,384,96,96,
    [Windows.Media.PixelFormats]::Bgra32,$null,$atlas,4096)
$encoder = [Windows.Media.Imaging.PngBitmapEncoder]::new()
$encoder.Frames.Add([Windows.Media.Imaging.BitmapFrame]::Create($result))
$output = [IO.File]::Open($OutputAtlas, [IO.FileMode]::CreateNew, [IO.FileAccess]::Write)
try { $encoder.Save($output) } finally { $output.Dispose() }
