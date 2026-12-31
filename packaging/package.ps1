# Makes the release files of one architecture in out\release, from an exe already built with build.ps1:
#   FileTools-<version>-win-<arch>-portable.exe and FileTools-<version>-win-<arch>-setup.exe
# Usage:  .\packaging\package.ps1 -Arch x64
#         .\packaging\package.ps1 -Arch x64 -PreviousExe old.exe -PreviousVersion 1.3.1
#             makes instead, in out\previous, the installer of an older version that test-package.ps1 updates from.
param(
    [Parameter(Mandatory)][ValidateSet("x64", "x86", "arm64")][string]$Arch,
    [string]$PreviousExe,
    [string]$PreviousVersion,
    [string]$BuildDir
)
$ErrorActionPreference = "Stop"
$root = Split-Path $PSScriptRoot
$build = if ($BuildDir) { $BuildDir } elseif ($Arch -eq "x64") { "$root\build" } else { "$root\out\build-$Arch" }
$version = [regex]::Match([IO.File]::ReadAllText("$root\CMakeLists.txt"), 'project\(FileTools VERSION (\d+\.\d+\.\d+)').Groups[1].Value

# Inno Setup: the one on the PATH or a pinned copy from NuGet, which does not touch the system.
$iscc = (Get-Command iscc -ErrorAction SilentlyContinue).Source
if (-not $iscc) {
    $innoVersion = "7.1.1"
    $innoHash = "116CC1548C861F2F9BB9AEF9B3017ED834E49804B6435853A8B6BA2E8F76BA67"
    $inno = "$root\out\tools\inno-$innoVersion"
    $iscc = "$inno\tools\ISCC.exe"
    if (-not (Test-Path $iscc)) {
        New-Item -ItemType Directory -Force $inno | Out-Null
        $zip = "$inno.zip"
        $ProgressPreference = "SilentlyContinue"
        Invoke-WebRequest "https://www.nuget.org/api/v2/package/Tools.InnoSetup/$innoVersion" -OutFile $zip -UseBasicParsing
        if ((Get-FileHash $zip -Algorithm SHA256).Hash -ne $innoHash) { throw "Inno Setup: el hash no coincide" }
        Expand-Archive $zip $inno -Force
        Remove-Item $zip
    }
}

$output = if ($PreviousExe) { "$root\out\previous" } else { "$root\out\release" }
$stage = "$root\out\stage-$Arch"
New-Item -ItemType Directory -Force $output, $stage | Out-Null
$source = if ($PreviousExe) { $PreviousExe } else { "$build\Release\FileTools.exe" }
if ($PreviousExe) { $version = $PreviousVersion }
Copy-Item $source "$stage\FileTools.exe" -Force
Copy-Item "$build\THIRD-PARTY-NOTICES.txt" $stage -Force
if (-not $PreviousExe) { Copy-Item $source "$output\FileTools-$version-win-$Arch-portable.exe" -Force }

& $iscc /Qp "/DVersion=$version" "/DArch=$Arch" "/DBuildDir=$stage" "/DOutputDir=$output" "$PSScriptRoot\installer.iss"
if ($LASTEXITCODE) { throw "Inno Setup falló ($LASTEXITCODE)" }
Get-ChildItem $output -Filter "*-win-$Arch-*" | ForEach-Object { "{0}  {1:N1} MB" -f $_.Name, ($_.Length / 1MB) }
