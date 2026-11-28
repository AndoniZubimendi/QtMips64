# WinMIPS64 — port Qt6

Port portable de WinMIPS64 a **Qt 6 / C++17**. La aplicación MFC original se
conserva intacta; este directorio contiene una implementación paralela que
reutiliza el motor de simulación y reconstruye toda la interfaz sobre Qt
Widgets.

## Estado

El port compila y funciona en Linux con Qt 6.12 y fue verificado con:

- ensamblado en dos pasadas (`first_pass` / `second_pass`);
- instrucciones enteras, saltos, bucles, memoria y punto flotante;
- terminal de E/S mapeada en memoria (salida, entrada por teclado y gráficos);
- reset simple/completo, breakpoints, forwarding, delay slot, BTB y multi-paso;
- persistencia de opciones, último directorio y último archivo;
- pruebas automáticas del motor (`ctest`).

Todavía no se compiló en Windows ni en macOS desde este entorno. El código es
C++17 estándar y la UI usa únicamente Qt Widgets, pero conviene hacer una
verificación con MSVC y con el kit de Qt de cada plataforma antes de publicar
binarios.

## Requisitos

- CMake 3.21 o superior.
- Un compilador con C++17.
- Qt 6.2 o superior con el módulo **Widgets**.
- Ninja (recomendado) o el generador nativo de la plataforma.

## Compilar y ejecutar

Linux/macOS:

```sh
cmake -S qt -B qt/build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build qt/build
./qt/build/winmips64qt
```

Windows (Visual Studio 2022, Qt instalado con el Qt Maintenance Tool):

```bat
cmake -S qt -B qt\build -G "Visual Studio 17 2022" -A x64 ^
      -DCMAKE_PREFIX_PATH=C:\Qt\6.8.0\msvc2022_64
cmake --build qt\build --config Release
qt\build\Release\winmips64qt.exe
```

También se puede abrir un programa directamente:

```sh
./qt/build/winmips64qt qt/examples/suma.s
```

o arrastrar un archivo `.s` / `.asm` sobre la ventana.

## Ejemplos

En `qt/examples/` hay programas listos para probar:

- `hola.s`: salida de texto por la terminal MMIO;
- `suma.s`: bucle y salida de un entero;
- `eco.s`: entrada de un entero por teclado y eco.

```sh
./qt/build/winmips64qt qt/examples/hola.s
```

## Pruebas

```sh
ctest --test-dir qt/build --output-on-failure
```

El ejecutable de pruebas no depende de Qt. Verifica el ensamblador, la
simulación, la memoria, la terminal, los resets y los cambios de arquitectura.

## Estructura

```text
qt/
  CMakeLists.txt
  core/                 motor portable, sin dependencias de Qt ni MFC
    types.h             tipos de ancho fijo y constantes del simulador
    utils.h/.cpp        empaquetado de datos y utilidades del ensamblador
    pipeline.cpp        pipeline de MIPS64 (adaptado del original)
    simulator.h/.cpp    ensamblador, carga de archivos, estado y ejecución
  ui/                   interfaz Qt Widgets
    main.cpp
    mainwindow.h/.cpp   MDI, menús, acciones, temporizador de ejecución
    views.h/.cpp        código, registros, datos, pipeline, ciclos, stats, E/S
    dialogs.h/.cpp      arquitectura y edición de valores
  resources/            ícono de la aplicación
  tests/                pruebas del motor
```

La UI imita la organización MDI del original: una ventana principal con
subventanas para código, registros, memoria de datos, pipeline, ciclos,
estadísticas, instrucciones y terminal. El teclado y los atajos siguen el
esquema de WinMIPS64 (F4, F7, F8, F10, Ctrl+R, Ctrl+F, Ctrl+A, Ctrl+T, F5).

## Decisiones del port

- **Motor separado de la UI.** `CWinMIPS64Doc` mezclaba el ensamblador con
  `CDocument`, diálogos y la barra de estado. En `core/Simulator` esas
  responsabilidades quedaron separadas: la UI sólo lee el estado y llama a
  operaciones como `loadFile`, `step`, `stepMulti`, `reset` o `inputChar`.
- **Tipos de ancho fijo.** `WORD32` era `unsigned long` en MFC (64 bits en
  Linux). Ahora se usan `uint8_t`/`uint16_t`/`uint32_t`/`uint64_t`, lo que hace
  que las palabras de instrucción y los registros tengan el tamaño correcto en
  todas las plataformas.
- **Accesos no alineados portables.** El original accedía a memoria con casts
  como `*(WORD32*)&data[i]`. El port usa `loadRaw`/`storeRaw`, que ensamblan y
  desensamblan little-endian byte a byte, sin problemas de alineación ni de
  aliasing estricto.
- **Archivos de entrada tolerantes.** Se aceptan finales de línea CRLF y BOM
  UTF-8, algo habitual en archivos creados en Windows.
- **Configuración portable.** `winmips64.ini`, `winmips64.las` y
  `winmips64.pth` se reemplazaron por `QSettings`; se recuerdan las opciones,
  la geometría, el último directorio y el último archivo.
- **Locale numérico fijo.** El ensamblador y la visualización de punto flotante
  usan el locale `C`, para que el separador decimal sea siempre `.` aunque el
  sistema esté configurado con coma decimal.
- **Vistas dibujadas a mano.** El código, los registros, la memoria, el
  pipeline, los ciclos y la terminal se dibujan con `QPainter`; no se
  reutilizaron los recursos `.rc` de MFC.

## Diferencias conocidas

- La ventana de ciclos ahora muestra el histograma de etapas; en el proyecto
  MFC la plantilla de esa ventana apuntaba a una `CView` genérica.
- Se agregó una ventana de instrucciones (la clase `CInstructView` existía en
  MFC pero no estaba asociada a ninguna plantilla de documento).
- El port mantiene un único programa/documento cargado a la vez. Las
  subventanas (código, registros, memoria, etc.) son vistas de ese mismo
  estado; no se implementó el manejo de múltiples documentos simultáneos del
  MDI original.
- La barra de herramientas, la impresión, OLE y las asociaciones de archivos
  de Windows no se portaron. La barra de herramientas ya estaba deshabilitada
  en el original.
- La disposición inicial de las subventanas es una mosaico propio; el menú
  **Ventana → Mosaico** usa el mosaico estándar de `QMdiArea`.
- El motor de `qt/core` es una adaptación del motor MFC. Si se corrige un bug
  en `src/pipeline.cpp` o en el ensamblador original, hay que replicarlo en
  `qt/core`; se eligió esta duplicación para no tocar la compilación MFC
  existente. Una evolución posible es extraer un único motor compartido y
  hacer que ambas interfaces lo consuman.

## Créditos

WinMIPS64 fue creado por **Mike Scott** y mantenido por **Andoni Zubimendi**.
Este port conserva los algoritmos y el comportamiento del simulador original.
