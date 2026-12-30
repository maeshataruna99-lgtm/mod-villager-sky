param(
    [Parameter(Mandatory)][string]$CommonLibSource,
    [Parameter(Mandatory)][string]$CommonLibBuild,
    [string]$CMake = ''
)
$ErrorActionPreference = 'Stop'
if (-not $CMake) {
    $cmd = Get-Command cmake -ErrorAction SilentlyContinue
    if ($cmd) {
        $CMake = $cmd.Source
    } else {
        $vsCmake = 'C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe'
        if (Test-Path $vsCmake) { $CMake = $vsCmake } else { throw 'cmake not found in PATH or VS BuildTools' }
    }
}
$root = Split-Path $PSScriptRoot
$build = Join-Path $root 'build/native'
& $CMake -S "$root/native" -B $build -G 'Visual Studio 17 2022' -A x64 "-DCOMMONLIB_SOURCE=$CommonLibSource" "-DCOMMONLIB_BUILD=$CommonLibBuild"
if ($LASTEXITCODE) { throw 'CMake configuration failed' }
& $CMake --build $build --config Release --parallel 2
if ($LASTEXITCODE) { throw 'Native build failed' }
& $CMake --install $build --config Release --prefix "$root/out/VillageFactory-v1"
if ($LASTEXITCODE) { throw 'Package staging failed' }
