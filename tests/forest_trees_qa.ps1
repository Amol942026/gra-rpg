param([switch]$NoAudio,[switch]$BuildOnly,[ValidatePattern('^[\p{L}0-9][\p{L}0-9_ .-]*$')][string]$OutputName=('qa-forest-trees-'+[DateTime]::Now.ToString('yyyyMMdd-HHmmss-fff')))
$ErrorActionPreference='Stop'
if(!$NoAudio){throw 'Forest tree diagnostics require -NoAudio'}
Set-Location -LiteralPath (Split-Path -Parent $PSScriptRoot)
$compilerDirectory=Join-Path $PWD 'tools/w64devkit/bin'
$env:PATH=$compilerDirectory+';'+$env:PATH
$raylibDirectory=Join-Path $PWD 'external/raylib-5.5_win64_mingw-w64'
$arguments=@('-std=c++17','-O2','-DNDEBUG','-Wa,-mbig-obj','-Wall','-Wextra','-Wno-misleading-indentation','-Wno-narrowing',"-I$raylibDirectory/include","-L$raylibDirectory/lib",'-lraylib','-lopengl32','-lgdi32','-lwinmm','-ldwmapi','-ld3d11','-ldxgi','-ld3dcompiler','-Wl,--wrap=glfwSwapBuffers','-static')
$qaRoot=Join-Path $PWD 'dist/qa-local'
[void][IO.Directory]::CreateDirectory($qaRoot)
$program=Join-Path $qaRoot 'forest_trees_qa.exe'
$report=Join-Path 'C:/AI2D/pipeline/runs' $OutputName
if(!$BuildOnly -and (Test-Path -LiteralPath $report)){throw "A report already exists at $report"}
& (Join-Path $compilerDirectory 'g++.exe') 'tests/forest_trees_qa.cpp' 'src/sync_present.cpp' @arguments '-o' $program
if($LASTEXITCODE -ne 0){throw 'Forest tree diagnostic build failed'}
if(!$BuildOnly){
 $job=Start-Process -FilePath $program -WorkingDirectory (Join-Path $PWD 'dist') -ArgumentList '--no-audio','--background-test',('"'+$report+'"') -WindowStyle Hidden -Wait -PassThru
 if($job.ExitCode -ne 0 -or !(Test-Path -LiteralPath "$report/checks.txt")){throw "Forest tree diagnostic failed in $report"}
 Write-Output $report
}
