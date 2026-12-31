#requires -Version 7.0
param(
 [switch]$NoAudio,
 [ValidatePattern('^[a-zA-Z0-9][a-zA-Z0-9_.-]*$')][string]$OutputName=('qa-balance-'+[DateTime]::Now.ToString('yyyyMMdd-HHmmss-fff')),
 [switch]$FromDist,
 [string]$HelperRoot
)
$ErrorActionPreference='Stop'
if(!$NoAudio){throw 'Test balansu wymaga -NoAudio.'}
$repo=Split-Path -Parent $PSScriptRoot
$work=Join-Path $repo 'dist/qa-local' $OutputName
$report=Join-Path 'C:\AI2D\pipeline\runs' $OutputName
if((Test-Path -LiteralPath $work) -or (Test-Path -LiteralPath $report)){throw 'Wybierz nową nazwę próby.'}
New-Item -ItemType Directory -Path $work,$report,(Join-Path $work 'profile') | Out-Null
$helper=Join-Path $work 'balance_qa.exe'
$oldPath=$env:PATH
$oldLocal=$env:LOCALAPPDATA
Push-Location -LiteralPath $repo
try {
 $env:LOCALAPPDATA=Join-Path $work 'profile'
 if($HelperRoot){
  Copy-Item -LiteralPath (Join-Path $HelperRoot 'balance_qa.exe') -Destination $helper
 } else {
  $compilerDirectory=Join-Path $repo 'tools/w64devkit/bin'
  $env:PATH=$compilerDirectory+';'+$oldPath
  $raylibDirectory=Join-Path $repo 'external/raylib-5.5_win64_mingw-w64'
  $arguments=@('-std=c++17','-O1','-DNDEBUG','-Wall','-Wextra','-Wno-misleading-indentation','-Wno-narrowing','-Wa,-mbig-obj',"-I$raylibDirectory/include","-L$raylibDirectory/lib",'-lraylib','-lopengl32','-lgdi32','-lwinmm','-ldwmapi','-ld3d11','-ldxgi','-ld3dcompiler','-Wl,--wrap=glfwSwapBuffers','-static')
  & (Join-Path $compilerDirectory 'g++.exe') 'tests/balance_qa.cpp' 'src/sync_present.cpp' @arguments '-o' $helper 2> (Join-Path $report 'compiler.log')
  if($LASTEXITCODE -ne 0){throw "Kompilacja nie powiodła się. Sprawdź $report\compiler.log"}
 }
 $assets=if($FromDist){'dist/assets'}else{'assets'}
 Copy-Item -LiteralPath $assets -Destination (Join-Path $work 'assets') -Recurse
 $job=Start-Process -FilePath $helper -ArgumentList '--no-audio','checks' -WorkingDirectory $work -WindowStyle Hidden -Wait -PassThru -RedirectStandardOutput (Join-Path $report 'balance.log') -RedirectStandardError (Join-Path $report 'errors.log')
 foreach($folder in 'checks','qa-v13','qa-v27'){
  $path=Join-Path $work $folder
  if(Test-Path -LiteralPath $path){Copy-Item -LiteralPath $path -Destination $report -Recurse}
 }
 if($job.ExitCode -ne 0){throw "Błąd testu balansu. Sprawdź $report"}
 $python=Join-Path $HOME '.cache/codex-runtimes/codex-primary-runtime/dependencies/python/python.exe'
 & $python 'tools/media/verify_balance.py' --qa (Join-Path $report 'checks') --no-audio > (Join-Path $report 'independent.log')
 if($LASTEXITCODE -ne 0){throw "Błąd weryfikacji wyników testu w $report"}
 $verified=Get-Content -LiteralPath (Join-Path $report 'checks/verification.json') -Raw | ConvertFrom-Json
 [pscustomobject]@{work=$work;report=$report;tests=$verified}
} finally {
 $env:PATH=$oldPath
 $env:LOCALAPPDATA=$oldLocal
 Pop-Location
}
