# Tests the release files on a clean machine: metadata, portable, and installing, updating and uninstalling.
# It uses the real registry keys and the default folder, so it only runs in GitHub Actions.
# Usage:  .\packaging\test-package.ps1 -Arch x64 -Version 1.4.0 -Release <folder> -Previous <folder>
param(
    [Parameter(Mandatory)][string]$Arch,
    [Parameter(Mandatory)][string]$Version,
    [Parameter(Mandatory)][string]$Release,
    [Parameter(Mandatory)][string]$Previous
)
$ErrorActionPreference = "Stop"
if (-not $env:GITHUB_ACTIONS) { throw "Solo para GitHub Actions: cambiaría los ajustes y la instalación de este equipo." }

Add-Type -Namespace FT -Name User32 -MemberDefinition @"
[DllImport("user32.dll", CharSet = CharSet.Unicode)] public static extern IntPtr FindWindow(string cls, string title);
[DllImport("user32.dll")] public static extern bool PostMessage(IntPtr hwnd, uint msg, IntPtr wp, IntPtr lp);
"@

function Assert($Condition, [string]$What) {
    if (-not $Condition) { throw "FALLO: $What" }
    Write-Host "ok  $What"
}
function Get-MainWindow { [FT.User32]::FindWindow("FileTools.Main", [NullString]::Value) }
function Wait-Until([scriptblock]$Condition, [int]$Seconds = 20) {
    for ($i = 0; $i -lt $Seconds * 4; $i++) { if (& $Condition) { return $true }; Start-Sleep -Milliseconds 250 }
    return $false
}
function Invoke-Setup([string]$File, [string[]]$Arguments) {
    $p = Start-Process $File -ArgumentList $Arguments -PassThru -Wait
    Assert ($p.ExitCode -eq 0) "$(Split-Path $File -Leaf) termina con código 0 (dio $($p.ExitCode))"
}
function Get-Installed {
    @(Get-ItemProperty "HKCU:\Software\Microsoft\Windows\CurrentVersion\Uninstall\*", `
        "HKLM:\Software\Microsoft\Windows\CurrentVersion\Uninstall\*", `
        "HKLM:\Software\WOW6432Node\Microsoft\Windows\CurrentVersion\Uninstall\*" -ErrorAction SilentlyContinue |
        Where-Object { $_.DisplayName -eq "FileTools" })
}

$portable = Join-Path $Release "FileTools-$Version-win-$Arch-portable.exe"
$setup = Join-Path $Release "FileTools-$Version-win-$Arch-setup.exe"
$oldSetup = (Get-ChildItem $Previous -Filter "*-win-$Arch-setup.exe").FullName
$settings = "HKCU:\Software\FileTools"
$run = "HKCU:\Software\Microsoft\Windows\CurrentVersion\Run"
$silent = "/VERYSILENT", "/SUPPRESSMSGBOXES", "/NORESTART"

Write-Host "--- Metadatos"
foreach ($file in $portable, $setup) {
    $info = (Get-Item $file).VersionInfo
    $name = Split-Path $file -Leaf
    Assert ($info.ProductName.Trim() -eq "FileTools") "$name producto"
    Assert ($info.FileDescription.Trim()) "$name descripción"
    Assert ("$($info.FileMajorPart).$($info.FileMinorPart).$($info.FileBuildPart)" -eq $Version) "$name versión"
    Assert ($info.CompanyName.Trim() -eq "FranciscoFdez05") "$name editor"
    Assert ($info.LegalCopyright.Trim() -match "^© \d{4} FranciscoFdez05$") "$name copyright"
}

Write-Host "--- Portable"
$work = Join-Path $env:RUNNER_TEMP "portable-$Arch"
New-Item -ItemType Directory -Force $work | Out-Null
Copy-Item (Join-Path (Split-Path $PSScriptRoot) "docs\icon.png") "$work\icon.png"
$p = Start-Process $portable -ArgumentList "--run", "to:webp", "--defaults", "`"$work\icon.png`"" -PassThru -Wait
Assert ($p.ExitCode -eq 0 -and (Get-Item "$work\icon.webp").Length -gt 500) "convierte un PNG a WEBP"
$app = Start-Process $portable -PassThru
Assert (Wait-Until { (Get-MainWindow) -ne [IntPtr]::Zero }) "se queda abierto en la bandeja"
[FT.User32]::PostMessage((Get-MainWindow), 0x10, [IntPtr]::Zero, [IntPtr]::Zero) | Out-Null
Assert ($app.WaitForExit(20000)) "se cierra"

Write-Host "--- Actualización"
Invoke-Setup $oldSetup $silent
$installed = Get-Installed
Assert ($installed.Count -eq 1) "la versión anterior queda instalada"
$oldVersion = $installed[0].DisplayVersion
$folder = $installed[0].InstallLocation.TrimEnd("\")
New-Item -Force $settings | Out-Null
if (-not (Test-Path $run)) { New-Item -Force $run | Out-Null }  # a new Windows account may lack it
Set-ItemProperty $settings Quality 75 -Type DWord
Set-ItemProperty $settings LauncherApps "C:\Windows\notepad.exe"
Set-ItemProperty $run FileTools '"C:\Portable\FileTools.exe"'
$app = Start-Process "$folder\FileTools.exe" -PassThru
Assert (Wait-Until { (Get-MainWindow) -ne [IntPtr]::Zero }) "la versión anterior está abierta"
Invoke-Setup $setup $silent
Assert ($app.HasExited) "el instalador cierra la copia abierta"
$installed = Get-Installed
Assert ($installed.Count -eq 1) "hay una sola instalación"
Assert ($installed[0].DisplayVersion -eq $Version) "pasa de $oldVersion a $Version"
Assert ($installed[0].InstallLocation.TrimEnd("\") -eq $folder) "en la misma carpeta"
Assert ((Get-FileHash "$folder\FileTools.exe").Hash -eq (Get-FileHash $portable).Hash) "el programa es el nuevo"
Assert (Test-Path "$folder\THIRD-PARTY-NOTICES.txt") "incluye los avisos de licencia"
$values = Get-ItemProperty $settings
Assert ($values.Quality -eq 75 -and $values.LauncherApps -eq "C:\Windows\notepad.exe") "conserva los ajustes"
Assert ((Get-ItemProperty $run).FileTools -eq "`"$folder\FileTools.exe`"") "Iniciar con Windows apunta a la copia instalada"
$shortcut = Join-Path ([Environment]::GetFolderPath("Programs")) "FileTools.lnk"
Assert (Test-Path $shortcut) "acceso en el menú Inicio"
Assert (-not (Test-Path (Join-Path ([Environment]::GetFolderPath("Desktop")) "FileTools.lnk"))) "sin icono de escritorio si no se pide"
Start-Process "$folder\FileTools.exe"
Assert (Wait-Until { (Get-MainWindow) -ne [IntPtr]::Zero }) "la versión instalada se abre"

Write-Host "--- Desinstalación"
Invoke-Setup "$folder\unins000.exe" $silent
Assert (Wait-Until { -not (Test-Path "$folder\FileTools.exe") }) "borra el programa, aunque estuviera abierto"
Assert ((Get-Installed).Count -eq 0) "desaparece de la lista de programas"
Assert (-not (Test-Path $shortcut)) "borra el acceso del menú Inicio"
Assert ($null -eq (Get-ItemProperty $run).FileTools) "ya no se inicia con Windows"
