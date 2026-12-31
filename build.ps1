# Builds build\Release\FileTools.exe with the newest Visual Studio found.
# Usage:  .\build.ps1            (Release)
#         .\build.ps1 -Config Debug
#         .\build.ps1 -Arch x86  (or arm64; goes to out\build-<arch>)
#         .\build.ps1 -Test      (and runs the tests; needs Python)
param(
    [string]$Config = "Release",
    [ValidateSet("x64", "x86", "arm64")][string]$Arch = "x64",
    [switch]$Test,
    [string]$BuildDir = $(if ($Arch -eq "x64") { "$PSScriptRoot\build" } else { "$PSScriptRoot\out\build-$Arch" })
)
$ErrorActionPreference = "Stop"

$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
if (-not (Test-Path $vswhere)) { throw "Visual Studio no encontrado (falta vswhere.exe)." }
$vs = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (-not $vs) { throw "Instala Visual Studio con la carga de trabajo 'Desarrollo para el escritorio con C++'." }

# CMake: the one on the PATH, a local copy in out\tools, or the one bundled with Visual Studio.
$cmake = @(
    (Get-Command cmake -ErrorAction SilentlyContinue).Source
    "$PSScriptRoot\out\tools\cmake\data\bin\cmake.exe"
    "$vs\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
) | Where-Object { $_ -and (Test-Path $_) } | Select-Object -First 1
if (-not $cmake) { throw "CMake no encontrado. Instálalo con: winget install Kitware.CMake" }

# vcpkg: VCPKG_ROOT if set, otherwise the copy bundled with Visual Studio.
$vcpkgRoot = if ($env:VCPKG_ROOT) { $env:VCPKG_ROOT } else { Join-Path $vs "VC\vcpkg" }
$toolchain = Join-Path $vcpkgRoot "scripts\buildsystems\vcpkg.cmake"
if (-not (Test-Path $toolchain)) { throw "No se encontró vcpkg en $vcpkgRoot. Define VCPKG_ROOT." }

$platform = @{ x64 = "x64"; x86 = "Win32"; arm64 = "ARM64" }[$Arch]
& $cmake -S $PSScriptRoot -B $BuildDir -A $platform "-DCMAKE_TOOLCHAIN_FILE=$toolchain" `
    "-DVCPKG_TARGET_TRIPLET=$Arch-windows-static"
if ($LASTEXITCODE) { exit $LASTEXITCODE }
& $cmake --build $BuildDir --config $Config
if ($LASTEXITCODE) { exit $LASTEXITCODE }
Write-Host "`nListo: $BuildDir\$Config\FileTools.exe"

if ($Test) {
    python "$PSScriptRoot\tests\check_i18n.py"
    if ($LASTEXITCODE) { exit $LASTEXITCODE }
    python "$PSScriptRoot\tests\run_tests.py" "$BuildDir\$Config\FileTools.exe"
    exit $LASTEXITCODE
}
