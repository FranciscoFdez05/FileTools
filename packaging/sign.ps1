# Signs a file with the certificate in CERTIFICATE (a .pfx in base64) and PASSWORD. Does nothing without one.
param([Parameter(Mandatory)][string]$File)
$ErrorActionPreference = "Stop"
if (-not $env:CERTIFICATE) { Write-Host "Sin certificado: $File no se firma."; return }
$pfx = Join-Path $env:RUNNER_TEMP "cert.pfx"
[IO.File]::WriteAllBytes($pfx, [Convert]::FromBase64String($env:CERTIFICATE))
try {
    $signtool = Get-ChildItem "${env:ProgramFiles(x86)}\Windows Kits\10\bin\*\x64\signtool.exe" | Sort-Object FullName | Select-Object -Last 1
    & $signtool.FullName sign /fd SHA256 /td SHA256 /tr http://timestamp.digicert.com /f $pfx /p $env:PASSWORD $File
    if ($LASTEXITCODE) { throw "No se pudo firmar $File" }
} finally { Remove-Item $pfx }
