# Writes the winget manifests of a published release to out\winget. To publish them, open a pull request to
# https://github.com/microsoft/winget-pkgs (for example: wingetcreate submit out\winget\<version>).
# Usage:  .\packaging\winget.ps1 -Version 1.4.0 -Release <folder with the installers>
param(
    [Parameter(Mandatory)][ValidatePattern('^\d+\.\d+\.\d+$')][string]$Version,
    [Parameter(Mandatory)][string]$Release
)
$ErrorActionPreference = "Stop"
$id = "FranciscoFdez05.FileTools"
$repo = "https://github.com/FranciscoFdez05/FileTools"
$dir = Join-Path (Split-Path $PSScriptRoot) "out\winget\$Version"
New-Item -ItemType Directory -Force $dir | Out-Null

$installers = foreach ($arch in "x64", "x86", "arm64") {
    $name = "FileTools-$Version-win-$arch-setup.exe"
    $hash = (Get-FileHash (Join-Path $Release $name) -Algorithm SHA256).Hash
    "- Architecture: $arch`n  InstallerUrl: $repo/releases/download/v$Version/$name`n  InstallerSha256: $hash"
}

function Write-Manifest([string]$Name, [string]$Type, [string]$Body) {
    $text = "# yaml-language-server: `$schema=https://aka.ms/winget-manifest.$Type.1.6.0.schema.json`n" +
        "PackageIdentifier: $id`nPackageVersion: $Version`n$($Body.Trim())`nManifestType: $Type`nManifestVersion: 1.6.0`n"
    [IO.File]::WriteAllText((Join-Path $dir $Name), $text.Replace("`r`n", "`n"))
}

Write-Manifest "$id.yaml" "version" "DefaultLocale: es-ES"
Write-Manifest "$id.installer.yaml" "installer" @"
MinimumOSVersion: 10.0.17763.0
InstallerType: inno
Scope: user
UpgradeBehavior: install
Installers:
$($installers -join "`n")
"@
Write-Manifest "$id.locale.es-ES.yaml" "defaultLocale" @"
PackageLocale: es-ES
Publisher: FranciscoFdez05
PublisherUrl: https://github.com/FranciscoFdez05
PackageName: FileTools
PackageUrl: $repo
License: MIT
LicenseUrl: $repo/blob/main/LICENSE
ShortDescription: Convierte, edita y gestiona archivos arrastrándolos a una rueda de cristal.
ReleaseNotesUrl: $repo/releases/tag/v$Version
Tags:
- convert
- images
- pdf
- ocr
- video
"@
Write-Host "Manifiestos en $dir"
