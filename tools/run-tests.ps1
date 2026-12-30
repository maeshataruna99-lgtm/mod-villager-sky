param(
    [string]$BuildDir = 'build/native',
    [string]$Config = 'Release',
    [string]$CTest = ''
)
$ErrorActionPreference = 'Stop'
if (-not $CTest) {
    $cmd = Get-Command ctest -ErrorAction SilentlyContinue
    if ($cmd) {
        $CTest = $cmd.Source
    } else {
        $vsCtest = 'C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\ctest.exe'
        if (Test-Path $vsCtest) { $CTest = $vsCtest } else { throw 'ctest not found in PATH or VS BuildTools' }
    }
}
$root = Split-Path $PSScriptRoot
Push-Location $root
try {
    Write-Host '=== Running C++ Simulation Unit Tests ==='
    & $CTest --test-dir $BuildDir -C $Config --output-on-failure
    if ($LASTEXITCODE) { throw "CTest failed with exit code $LASTEXITCODE" }

    Write-Host '=== Running Python ESP & Script Tests ==='
    & python -B -m unittest discover -s tests -v
    if ($LASTEXITCODE) { throw "Python unittest failed with exit code $LASTEXITCODE" }

    Write-Host '=== ALL OFFLINE TESTS PASSED ==='
} finally {
    Pop-Location
}
