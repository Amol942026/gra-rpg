# pwsh -File tests/render_optimization_qa.ps1 -NoAudio [-Visibility] [-Timings]
# The standard suite checks rigs and picking. -Visibility compares full
# scenes and texture uploads. -Timings adds paired completed-frame timings.
param(
    [switch]$NoAudio,
    [switch]$Visibility,
    [switch]$Timings,
    [ValidatePattern('^[\w][\w.-]*$')]
    [string]$OutputName=('qa-render-optimization-'+[DateTime]::Now.ToString('yyyyMMdd-HHmmss'))
)
$ErrorActionPreference='Stop'
if(!$NoAudio){throw 'Renderer QA requires -NoAudio'}
$project=Split-Path -Parent $PSScriptRoot
$work=Join-Path $project "dist/qa-local/$OutputName"
$report=Join-Path 'C:\AI2D\pipeline\runs' $OutputName
if((Test-Path -LiteralPath $work) -or (Test-Path -LiteralPath $report)){throw 'Use a fresh QA folder'}
New-Item -ItemType Directory -Path $work,$report|Out-Null
Copy-Item -LiteralPath (Join-Path $project 'assets') -Destination (Join-Path $work 'assets') -Recurse
$test=if($Visibility -or $Timings){'render_visibility_qa'}else{'render_optimization_qa'}
$helper=Join-Path $work "$test.exe"
$compiler=Join-Path $project 'tools/w64devkit/bin/g++.exe'
$raylib=Join-Path $project 'external/raylib-5.5_win64_mingw-w64'

function Invoke-RenderCheck([string]$Program,[string[]]$Flags,[string]$Log,[string]$Working){
    $quoted=foreach($flag in $Flags){'"'+$flag+'"'}
    $process=Start-Process -FilePath $Program -ArgumentList $quoted -WorkingDirectory $Working -WindowStyle Hidden -Wait -PassThru -RedirectStandardOutput "$report/$Log.log" -RedirectStandardError "$report/$Log.err.log"
    if($process.ExitCode -ne 0){
        Get-Content -LiteralPath "$report/$Log.err.log" -Tail 16
        throw "$Log failed ($($process.ExitCode)). See $report"
    }
}

$previousPath=$env:PATH
$previousLocal=$env:LOCALAPPDATA
try{
    $env:PATH=(Split-Path -Parent $compiler)+';'+$env:PATH
    $flags=@("tests/$test.cpp",'src/sync_present.cpp','-std=c++17','-O2','-Wa,-mbig-obj','-DNDEBUG',
        '-Wall','-Wextra','-Wno-misleading-indentation','-Wno-narrowing','-ffunction-sections','-fdata-sections',
        "-I$raylib/include","-L$raylib/lib",'-lraylib','-lopengl32','-lgdi32','-lwinmm','-ldwmapi','-ld3d11',
        '-ldxgi','-ld3dcompiler','-Wl,--wrap=glfwSwapBuffers','-Wl,--gc-sections','-static','-o',$helper)
    Invoke-RenderCheck $compiler $flags 'compile' $project
    $env:LOCALAPPDATA=Join-Path $report 'settings'
    $runFlags=@('--no-audio')
    if($Visibility -or $Timings){$runFlags+='--background-test'}
    $runFlags+=Join-Path $report 'checks'
    if($Timings){$runFlags+='--timings'}
    Invoke-RenderCheck $helper $runFlags 'run' $work
    Get-Content -LiteralPath "$report/run.log" -Tail 4
    Write-Output $report
}finally{
    $env:PATH=$previousPath
    $env:LOCALAPPDATA=$previousLocal
}
