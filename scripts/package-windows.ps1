param(
    [string]$BuildDir = "build",
    [string]$Configuration = "Release",
    [string]$Version = "1.1.0"
)

$ErrorActionPreference = "Stop"

$root = Split-Path -Parent $PSScriptRoot
$build = Join-Path $root $BuildDir

$exe = Join-Path $build "$Configuration\qtmips64.exe"
if (-not (Test-Path $exe)) {
    $exe = Join-Path $build "qtmips64.exe"
}
if (-not (Test-Path $exe)) {
    throw "No se encontró qtmips64.exe en '$build'. Compilá primero en configuración $Configuration."
}

$stageName = "QtMips64-$Version-win64"
$stage = Join-Path $root $stageName
if (Test-Path $stage) {
    Remove-Item -Recurse -Force $stage
}
New-Item -ItemType Directory -Force -Path $stage | Out-Null

Copy-Item $exe (Join-Path $stage "qtmips64.exe")

$windeployqt = Get-Command windeployqt -ErrorAction Stop
& $windeployqt.Source --release --compiler-runtime (Join-Path $stage "qtmips64.exe")
if ($LASTEXITCODE -ne 0) {
    throw "windeployqt falló con código $LASTEXITCODE."
}

Copy-Item (Join-Path $root "examples") $stage -Recurse
Copy-Item (Join-Path $root "docs") $stage -Recurse
Copy-Item (Join-Path $root "README.md") $stage
Copy-Item (Join-Path $root "CHANGELOG.md") $stage
Copy-Item (Join-Path $root "LICENSE") $stage
Copy-Item (Join-Path $root "NOTICE") $stage

$zip = Join-Path $root "$stageName.zip"
if (Test-Path $zip) {
    Remove-Item -Force $zip
}
Compress-Archive -Path (Join-Path $stage "*") -DestinationPath $zip -CompressionLevel Optimal

Write-Output $zip
