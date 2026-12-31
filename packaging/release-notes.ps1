# Text of a release: its section of CHANGELOG.md plus how to install it.
# Usage:  .\packaging\release-notes.ps1 -Version 1.4.0 -Output notes.md
param([Parameter(Mandatory)][string]$Version, [Parameter(Mandatory)][string]$Output)
$ErrorActionPreference = "Stop"
$text = [IO.File]::ReadAllText((Join-Path (Split-Path $PSScriptRoot) "CHANGELOG.md")).Replace("`r`n", "`n")
$match = [regex]::Match($text, "(?ms)^## $([regex]::Escape($Version))\b[^\n]*\n(.*?)(?=^## |\z)")
$changes = $match.Groups[1].Value.Trim()
if (-not $changes) { throw "CHANGELOG.md no tiene la sección $Version" }
# GitHub shows every line break of a release, so the wrapped lines of the file are joined.
$changes = [regex]::Replace($changes, "\n[ ]+(?!- )(?=\S)", " ")
$install = @"
### Instalación

- **Con instalador** (recomendado): descarga ``FileTools-$Version-win-x64-setup.exe``. No pide permisos de administrador.
- **Sin instalar nada:** descarga ``FileTools-$Version-win-x64-portable.exe`` y ábrelo.
- Los archivos ``x64`` sirven para casi todos los PC. Usa ``arm64`` en equipos con procesador ARM (Snapdragon) y ``x86`` solo en Windows de 32 bits.
- Los archivos no llevan firma digital, así que Windows SmartScreen puede mostrar una advertencia. Puedes comprobar que son los originales comparando su hash SHA-256 con el de ``SHA256SUMS``.
"@.Replace("`r`n", "`n")
[IO.File]::WriteAllText([IO.Path]::GetFullPath((Join-Path $PWD $Output)), "$changes`n`n$install`n")
