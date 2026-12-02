param(
    [string]$BuildDir = "build",
    [string]$Configuration = "Release",
    [string]$Version = "1.5.0",
    [string]$DocsDir = "site"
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

# Para que el ZIP sea realmente portable, copiar las DLLs del runtime MSVC en
# lugar de depender de ejecutar vc_redist.x64.exe.
if ($env:VCToolsRedistDir) {
    $crtRoot = Join-Path $env:VCToolsRedistDir "x64"
    $crtDir = Get-ChildItem $crtRoot -Directory -ErrorAction SilentlyContinue |
        Where-Object { $_.Name -like "Microsoft.VC*.CRT" } |
        Select-Object -First 1
    if ($crtDir) {
        Copy-Item (Join-Path $crtDir.FullName "*.dll") $stage -Force
    }
}
Remove-Item (Join-Path $stage "vc_redist.x64.exe") -ErrorAction SilentlyContinue

Copy-Item (Join-Path $root "examples") $stage -Recurse
Copy-Item (Join-Path $root "docs") $stage -Recurse

$docsSource = Join-Path $root $DocsDir
foreach ($pdf in @("QtMips64-manual.pdf", "QtMips64-set-instr.pdf")) {
    $source = Join-Path $docsSource $pdf
    if (Test-Path $source) {
        Copy-Item $source (Join-Path $stage "docs")
    } else {
        Write-Warning "No se encontró $pdf; el ZIP no incluirá ese PDF."
    }
}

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
