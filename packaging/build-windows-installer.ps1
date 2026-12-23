# Genera el instalador de Windows (setup.exe) para Formación católica.
#
# Uso (PowerShell):
#   powershell -ExecutionPolicy Bypass -File packaging\build-windows-installer.ps1
#
# Requiere NSIS instalado. La carpeta desplegada debe existir en:
#   dist\Formacion_catolica-<version>-win64\

$ErrorActionPreference = "Stop"

$Root = Split-Path -Parent $PSScriptRoot
$Version = (Select-String -Path "$Root\CMakeLists.txt" -Pattern 'project\(.* VERSION ([0-9][0-9.]*)' | Select-Object -First 1).Matches.Groups[1].Value
if (-not $Version) { $Version = "1.0.0" }

$SourceDir = "$Root\dist\Formacion_catolica-$Version-win64"
$Makensis = "${env:ProgramFiles(x86)}\NSIS\makensis.exe"
if (-not (Test-Path $Makensis)) { $Makensis = "$env:ProgramFiles\NSIS\makensis.exe" }
if (-not (Test-Path $Makensis)) { $Makensis = "makensis" }

if (-not (Test-Path "$SourceDir\bin\appFormacion_catolica.exe")) {
    throw "No existe la carpeta desplegada: $SourceDir"
}

Write-Host "==> Generando instalador para la versión $Version"
& $Makensis "-DAPP_VERSION=$Version" "-DSOURCE_DIR=$SourceDir" "$Root\installer\formacion-catolica.nsi"
if ($LASTEXITCODE -ne 0) { throw "NSIS falló con código $LASTEXITCODE" }

$Output = "$Root\dist\Formacion_catolica-$Version-win64-setup.exe"
if (-not (Test-Path $Output)) { throw "No se generó el instalador esperado: $Output" }
Write-Host "==> Instalador creado: $Output"
Get-Item $Output | Select-Object Name, Length, LastWriteTime
