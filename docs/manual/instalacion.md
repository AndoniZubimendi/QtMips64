# Instalación y ejecución

## Releases oficiales

Las versiones publicadas están en
<https://github.com/AndoniZubimendi/QtMips64/releases>.

Para Windows x64 se distribuye un ZIP portable:

- `QtMips64-<versión>-win64.zip`
- incluye Qt, plugins y ejemplos;
- no requiere instalar Qt.

## Compilar desde fuente

### Linux

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/qtmips64
```

### Windows

```bat
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 ^
      -DCMAKE_PREFIX_PATH=C:\Qt\6.8.0\msvc2022_64
cmake --build build --config Release
build\Release\qtmips64.exe
```

### macOS

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
open build/qtmips64.app
```

## Abrir un programa al iniciar

```sh
./build/qtmips64 examples/suma.s
```

También se puede arrastrar un archivo `.s` o `.asm` sobre la ventana.

## Arch Linux

El repositorio incluye un `PKGBUILD` en `packaging/arch/`. Se puede usar como
base para un paquete local o para publicar en AUR.
