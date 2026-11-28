# Releases

QtMips64 usa tags `vX.Y.Z` y GitHub Actions para publicar un ZIP portable de
Windows. El repositorio es público, por lo que los runners estándar de GitHub
(`windows-latest`) no consumen el saldo de minutos/compute de repositorios
privados.

## Antes de etiquetar

1. Actualizar la versión en:
   - `CMakeLists.txt` (`project(... VERSION ...)`);
   - `src/ui/main.cpp` (`setApplicationVersion`);
   - el diálogo Acerca de (`src/ui/mainwindow.cpp`);
   - `CHANGELOG.md`.
2. Ejecutar las pruebas localmente:
   ```sh
   cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
   cmake --build build
   ctest --test-dir build --output-on-failure
   ```
3. Hacer commit y push en `main`.

## Crear la release

```sh
git tag -a v1.1.0 -m "QtMips64 1.1.0"
git push origin v1.1.0
```

El workflow `.github/workflows/release-windows.yml` se dispara con tags `v*` y:

- instala Qt 6.8.2 para MSVC 2022 x64;
- compila en Release;
- ejecuta `qtmips64_core` y `qtmips64_reference`;
- ejecuta `scripts/package-windows.ps1`;
- genera `QtMips64-<versión>-win64.zip`;
- lo publica como asset del GitHub Release.

También se puede ejecutar manualmente desde **Actions → Release Windows →
Run workflow** indicando la versión. En ese caso genera el artifact, pero no
publica un release.

## Paquete portable

El ZIP contiene:

```text
QtMips64-1.1.0-win64/
  qtmips64.exe
  Qt6*.dll
  msvcp140.dll / vcruntime140.dll
  platforms/qwindows.dll
  translations/qtbase_es.qm
  examples/
  docs/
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

## Construcción local en Windows

```bat
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 ^
      -DCMAKE_PREFIX_PATH=C:\Qt\6.8.2\msvc2022_64
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
powershell -ExecutionPolicy Bypass -File scripts\package-windows.ps1 ^
      -Version 1.1.0
```

## Notas

- La firma de código es opcional, pero sin firma Windows puede mostrar
  advertencias de SmartScreen.
- macOS/Linux requerirán flujos propios (`macdeployqt`/notarización y
  AppImage/paquete nativo).
- Revisar el cumplimiento de la licencia de Qt al distribuir las DLLs.
