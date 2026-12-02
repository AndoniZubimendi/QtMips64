# Releases

QtMips64 usa tags `vX.Y.Z` y GitHub Actions para publicar releases multiplataforma.
El repositorio es público, por lo que los runners estándar de GitHub
(`windows-latest`, `ubuntu-24.04`, `macos-14`) no consumen saldo de minutos de
repositorios privados.

## Antes de etiquetar

1. Actualizar la versión en:
   - `CMakeLists.txt` (`project(... VERSION ...)`);
   - `src/ui/main.cpp` (`setApplicationVersion`);
   - el diálogo Acerca de (`src/ui/mainwindow_setup.cpp`);
   - `packaging/arch/PKGBUILD` y `packaging/arch/.SRCINFO`;
   - `CHANGELOG.md`.
2. Generar y revisar los PDFs de documentación:
   ```sh
   python3 docs/build-pdf.py
   python3 docs/build-iset.py
   ```
3. Verificar traducciones:
   ```sh
   cmake --build build --target check_translations
   ```
4. Ejecutar las pruebas localmente:
   ```sh
   cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
   cmake --build build
   ctest --test-dir build --output-on-failure
   ```
5. Hacer commit y push en `main`.

## Crear la release

```sh
git tag -a v1.5.0 -m "QtMips64 1.5.0"
git push origin v1.5.0
```

Se disparan los workflows:

- `.github/workflows/build-docs-pdf.yml`: genera el manual y el set de
  instrucciones en PDF y los deja como artefactos para los demás workflows.
- `.github/workflows/release-windows.yml`: compila Windows, ejecuta pruebas y
  publica `QtMips64-<versión>-win64.zip`.
- `.github/workflows/release-linux.yml`: compila en Ubuntu, genera `.deb`,
  `.rpm` y `.pkg.tar.zst` con `nfpm`, y los publica en la release.
- `.github/workflows/release-macos.yml`: compila el `.app`, ejecuta `macdeployqt`
  y genera el `.dmg` (artefacto; publicación automática al dispararse por tag).
- `.github/workflows/finalize-release.yml`: genera y sube `SHA256SUMS.txt` con
  los checksums de todos los artefactos.

También se pueden ejecutar manualmente desde **Actions → Run workflow**
indicando la versión. En ese caso generan artefactos, pero no publican un
release (salvo los que tengan `if: startsWith(github.ref, 'refs/tags/')`).

## Artefactos publicados

- `QtMips64-<versión>-win64.zip`
- `qtmips64_<versión>_amd64.deb`
- `qtmips64-<versión>-1.x86_64.rpm`
- `qtmips64-<versión>-1-x86_64.pkg.tar.zst`
- `QtMips64-<versión>-macos.dmg`
- `SHA256SUMS.txt`

## Paquete portable (Windows)

El ZIP contiene:

```text
QtMips64-<versión>-win64/
  qtmips64.exe
  Qt6*.dll
  msvcp140.dll / vcruntime140.dll
  platforms/qwindows.dll
  translations/qtbase_es.qm
  examples/
  docs/
    QtMips64-manual.pdf
    QtMips64-set-instr.pdf
  README.md
  CHANGELOG.md
  LICENSE
  NOTICE
```

`windeployqt` copia las DLLs, plugins y traducciones necesarias. El paquete no
necesita que Qt esté instalado en la máquina destino.

Probarlo siempre en una máquina Windows limpia, sin Qt instalado. Verificar:

- que abra sin errores de DLL faltante;
- que cargue los botones/traducciones en español;
- que abra y ejecute `examples/hola.s`;
- que la licencia `LICENSE`/`NOTICE` esté incluida.

## Paquetes Linux

Se generan desde `setup/linux/` con `nfpm`:

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release \
      -DQTMIPS64_RELEASE_DIR="$PWD/release"
cmake --build build --target package-local
cd setup/linux
sh ./stage.sh
NFPM=nfpm sh ./package.sh 1.5.0
```

Producen `.deb`, `.rpm` y `.pkg.tar.zst`. Los PDFs se instalan en
`/usr/share/doc/qtmips64/`. Arch Linux también tiene un `PKGBUILD` en
`packaging/arch/` para AUR.

En macOS, los PDFs se copian a
`QtMips64.app/Contents/Resources/docs/` antes de generar el `.dmg`.

Después de crear el tag, actualizar el checksum del tarball de Arch en
`packaging/arch/PKGBUILD` y `packaging/arch/.SRCINFO`.

## Construcción local en Windows

```bat
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 ^
      -DCMAKE_PREFIX_PATH=C:\Qt\6.8.2\msvc2022_64
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
powershell -ExecutionPolicy Bypass -File scripts\package-windows.ps1 ^
      -Version 1.5.0
```

## Notas

- La firma de código es opcional, pero sin firma Windows puede mostrar
  advertencias de SmartScreen.
- macOS/Linux requieren verificación local antes de publicar binarios para esas
  plataformas.
- Revisar el cumplimiento de la licencia de Qt al distribuir las DLLs.
- `SHA256SUMS.txt` permite verificar la integridad de los artefactos descargados.
