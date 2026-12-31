#requires -Version 7.0
param(
 [switch]$NoAudio,
 [string]$HelperRoot,
 [string]$OutputName=('qa-balance-package-'+[DateTime]::Now.ToString('yyyyMMdd-HHmmss-fff'))
)
$ErrorActionPreference='Stop'
if(!$NoAudio){throw 'Test wydania wymaga -NoAudio.'}
# Jedno wydanie ze zintegrowanym trybem DEV. Pracujemy na świeżej kopii z dist.
$repo=Split-Path -Parent $PSScriptRoot
$release=Join-Path $repo 'dist/Emberfall.exe'
$sha=(Get-FileHash -LiteralPath $release).Hash
$qa=& (Join-Path $PSScriptRoot 'balance_qa.ps1') -NoAudio -FromDist -OutputName $OutputName -HelperRoot $HelperRoot
$exe=Join-Path $qa.work 'Emberfall.exe'
Copy-Item -LiteralPath $release -Destination $exe
if((Get-FileHash -LiteralPath $exe).Hash -ne $sha){throw 'Plik gry zmienił się w czasie testu.'}
$assets=Join-Path $repo 'assets'
$staged=Join-Path $qa.work 'assets'
$files=Get-ChildItem -LiteralPath $staged -Recurse -File
if($files | Where-Object {$_.Extension -in @('.kra','.sif','.sifz','.blend','.csd','.mmp','.efs','.bak','.exe') -or $_.Name -eq 'AGENTS.md'}){
 throw 'W zasobach wydania wykryto projekt źródłowy, plik wykonywalny lub zapis.'
}
$count=0
foreach($asset in Get-ChildItem -LiteralPath $assets -Recurse -File){
 $name=[IO.Path]::GetRelativePath($assets,$asset.FullName)
 $target=Join-Path $staged $name
 if((Get-FileHash -LiteralPath $asset.FullName).Hash -ne (Get-FileHash -LiteralPath $target).Hash){throw "Inna wersja zasobu $name"}
 $count++
}
if($files.Count -ne $count){throw 'Wydanie zawiera dodatkowe pliki w folderze zasobów.'}
$oldLocal=$env:LOCALAPPDATA
$settings=Join-Path $qa.work 'audio-settings.cfg'
if(Test-Path -LiteralPath $settings){throw 'Cichy test utworzył plik preferencji w kopii QA.'}
try {
 $env:LOCALAPPDATA=Join-Path $qa.work 'profile'
 $job=Start-Process -FilePath $exe -ArgumentList '--startup-smoke','--windowed','--no-audio','--background-test','--opengl' -WorkingDirectory $qa.work -WindowStyle Hidden -Wait -PassThru
 if($job.ExitCode -ne 0){throw "Błąd startu wydania ($($job.ExitCode))"}
} finally {
 $env:LOCALAPPDATA=$oldLocal
}
$startupPath=Join-Path $qa.work 'startup-smoke.txt'
Copy-Item -LiteralPath $startupPath -Destination $qa.report
$startup=Get-Content -LiteralPath $startupPath
foreach($expected in 'Build edition: developer','Frames: 180','Audio device opened: no','Developer mode: 0','Developer menu open: 0','Main menu open: 1'){
 if($startup -notcontains $expected){throw "Nie potwierdzono warunku $expected"}
}
if(Test-Path -LiteralPath $settings){throw 'Test startu utworzył plik preferencji.'}
if((Get-FileHash -LiteralPath $release).Hash -ne $sha){throw 'Plik wydania zmienił się w trakcie testów.'}
$report=[ordered]@{status='PASS';exe_sha256=$sha.ToLowerInvariant();work=$qa.work;verified_assets=$count;tests=$qa.tests;startup_frames=180;audio_device_opened=$false;audio_preferences_unchanged=$true;integrated_developer_mode=$true}
$report | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath (Join-Path $qa.report 'package-verification.json') -Encoding utf8
$report | ConvertTo-Json -Depth 6
