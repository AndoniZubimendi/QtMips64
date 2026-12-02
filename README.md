# QtMips64

**QtMips64** es un simulador educativo de la arquitectura MIPS64 con interfaz
Qt6, pensado para ejecutarse en Linux, Windows y macOS. Es un **port del
proyecto WinMIPS64**, creado por Mike Scott y mantenido posteriormente por
Andoni Zubimendi.

- Proyecto original: **WinMIPS64** — <http://indigo.ie/~mscott>
- Repositorio oficial: <https://github.com/mcarrickscott/WinMIPS64>
- Versión base del port: **WinMIPS64 1.60**

QtMips64 conserva el motor de ensamblado y simulación de WinMIPS64 y reconstruye
la interfaz sobre Qt Widgets. La solución MFC/Visual Studio del proyecto
original no forma parte de esta rama.

## Documentación

- Sitio: <https://andonizubimendi.github.io/QtMips64/>
- PDF: <https://andonizubimendi.github.io/QtMips64/QtMips64-manual.pdf>
- Fuente: [`docs/`](docs/)

## Estado

El port compila y funciona en Linux con Qt 6.12. Fue verificado con:

- ensamblado en dos pasadas;
- instrucciones enteras, saltos, bucles, memoria y punto flotante;
- terminal de E/S mapeada en memoria (salida, entrada por teclado y gráficos);
- reset simple/completo, breakpoints, forwarding, delay slot, BTB y multi-paso;
- persistencia de opciones, último directorio y último archivo;
- pruebas automáticas del motor (`ctest`).

La release Windows x64 se compila y prueba mediante GitHub Actions. macOS
todavía no se probó desde este entorno; conviene verificar con un kit de Qt
antes de publicar binarios para esa plataforma. El código es C++20 estándar y
la UI usa únicamente Qt Widgets.

## Características

- Editor/visor de código ensamblador con breakpoints, validación en vivo y
  seguimiento del PC.
- Interfaz con paneles acoplables y perspectivas de trabajo.
- Bitácora de eventos de atascos, saltos y errores.
- Máquina del tiempo para retroceder y avanzar ciclos.
- Vistas vinculadas entre código, registros, ciclos, eventos y memoria.
- Ventanas de registros enteros y de punto flotante.
- Memoria de datos editable en hexadecimal o como `double`.
- Diagrama del pipeline y gráfico de ciclos por instrucción.
- Estadísticas de ejecución, CPI y atascos RAW/WAW/WAR/estructurales.
- Terminal con E/S mapeada en memoria y gráficos de 50×50 píxeles.
- Opciones de forwarding, delay slot, Branch Target Buffer y nombres de
  registros.
- Configuración de tamaño de memoria y latencias de las unidades funcionales.
- Interfaz traducible (inglés/español) con soporte Qt6 i18n.
- Apertura por línea de comandos o arrastrando archivos `.s` / `.asm`.

## Requisitos

- CMake 3.21 o superior.
- Un compilador con C++20.
- Qt 6.2 o superior con el módulo **Widgets**.
- Ninja (recomendado) o el generador nativo de la plataforma.

## Compilar y ejecutar

Linux:

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/qtmips64
```

macOS:

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
open build/qtmips64.app
```

Windows (Visual Studio 2022, con Qt instalado desde el Qt Maintenance Tool):

```bat
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 ^
      -DCMAKE_PREFIX_PATH=C:\Qt\6.8.0\msvc2022_64
cmake --build build --config Release
build\Release\qtmips64.exe
```

También se puede abrir un programa directamente:

```sh
./build/qtmips64 examples/suma.s
# macOS:
./build/qtmips64.app/Contents/MacOS/qtmips64 examples/suma.s
```

## Ejemplos

En `examples/` hay programas listos para probar:

- `hola.s`, `suma.s`, `eco.s`: ejemplos mínimos de terminal, bucles y entrada;
- `factorial.s`, `gcd.s`, `hailstone.s`, `ordenar.s`: algoritmos clásicos;
- `war.s`, `stall.s`, `ilp.s`, `daxpy.s`: ejemplos de hazards, ILP y FP;
- `terminal.s`: E/S interactiva completa.

```sh
./build/qtmips64 examples/hola.s
```

La descripción completa está en [`examples/README.md`](examples/README.md).

## Releases

Las releases se publican en GitHub con artefactos para varias plataformas:

- `QtMips64-<versión>-win64.zip`: portable de Windows, incluye `qtmips64.exe`,
  las DLLs/plugins de Qt, traducciones, ejemplos y los PDFs del manual y del set
  de instrucciones; no requiere tener Qt instalado en la máquina destino.
- `qtmips64_<versión>_amd64.deb`: paquete para Debian/Ubuntu. Incluye los PDFs
  en `/usr/share/doc/qtmips64/`.
- `qtmips64-<versión>-1.x86_64.rpm`: paquete para Fedora/RHEL/openSUSE.
- `qtmips64-<versión>-1-x86_64.pkg.tar.zst`: paquete para Arch Linux.
- `QtMips64-<versión>-macos.dmg`: aplicación macOS con los PDFs dentro del
  bundle.
- Arch Linux (AUR): `packaging/arch/PKGBUILD`.

La interfaz está traducida al inglés (idioma fuente) y al español. El idioma se
elige desde Configuración → Idioma o con la variable `QTMIPS64_LANG`.

El flujo de release está documentado en
[`docs/RELEASING.md`](docs/RELEASING.md). Las versiones publicadas están en
<https://github.com/AndoniZubimendi/QtMips64/releases>.

## Pruebas

```sh
ctest --test-dir build --output-on-failure
# En Windows con generador multiconfig:
ctest --test-dir build -C Release --output-on-failure
```

El ejecutable de pruebas no depende de Qt. Verifica el ensamblador, la
simulación, la memoria, la terminal, los gráficos, la entrada por teclado, los
resets y los cambios de arquitectura.

Para ejecutar la misma batería con AddressSanitizer y UndefinedBehaviorSanitizer:

```sh
cmake -S . -B build-asan -G Ninja -DCMAKE_BUILD_TYPE=Debug \
      -DQTMIPS64_SANITIZE=ON
cmake --build build-asan
ASAN_OPTIONS=detect_leaks=1 UBSAN_OPTIONS=halt_on_error=1 \
      ctest --test-dir build-asan --output-on-failure
```

Además, `qtmips64_reference_tests` ejecuta varios programas en distintas
configuraciones de forwarding, delay slot y BTB contra valores de referencia
generados con el `pipeline.cpp` oficial de WinMIPS64. Los detalles y las
diferencias esperadas están en [`tests/README.md`](tests/README.md).

## Estilo de código

Las convenciones de formato, llaves, indentación y nombres están en
[`docs/STYLE.md`](docs/STYLE.md). La configuración para editores y
`clang-format` está en `.editorconfig` y `.clang-format`.

## Estructura

```text
.
├── CMakeLists.txt
├── README.md
├── CHANGELOG.md
├── LICENSE               Apache License 2.0
├── NOTICE                atribución a WinMIPS64
├── src/
│   ├── core/             motor portable, sin dependencias de Qt ni MFC
│   │   ├── types.h       tipos de ancho fijo y constantes del simulador
│   │   ├── utils.h/.cpp  empaquetado de datos y utilidades del ensamblador
│   │   ├── pipeline.cpp  pipeline de MIPS64 adaptado de WinMIPS64
│   │   └── simulator.*   ensamblador, carga de archivos, estado y ejecución
│   └── ui/               interfaz Qt Widgets
│       ├── main.cpp
│       ├── mainwindow.*  docks, archivos, configuración y estado
│       ├── mainwindow_setup.*  acciones, menús, vistas y ajustes
│       ├── mainwindow_run.*    ejecución paso a paso y temporizador
│       ├── ui_utils.h    fuentes, colores y conversión de rutas
│       ├── views/        código, registros, datos, pipeline, ciclos, stats, E/S
│       └── dialogs.*     arquitectura y edición de valores
├── tests/                pruebas del motor
├── examples/             programas MIPS64 de ejemplo
├── resources/            ícono, recursos Qt y recurso de Windows
└── docs/                 referencia, release y guías de estilo
```

La UI usa paneles acoplables (`QDockWidget`) con perspectivas de trabajo:
Edición, Simulación, Pipeline, Entrada/Salida y Completa. Código y Editor
comparten el área central; registros, memoria, terminal, pipeline, ciclos y
eventos se organizan alrededor. Los atajos principales siguen el esquema de
WinMIPS64: F4, F7, F8, F10, F5, Ctrl+R, Ctrl+F, Ctrl+A y Ctrl+T. Para la
máquina del tiempo se agregan Shift+F7 y Shift+F8.

## Relación con WinMIPS64

El port se hizo en una rama separada para no alterar el proyecto MFC original.
En esta rama:

- se eliminaron la solución de Visual Studio y el código MFC;
- el motor se adaptó a C++20 portable;
- la interfaz se reimplementó con Qt Widgets;
- los archivos `.ini`, `.las` y `.pth` de Windows se reemplazaron por
  `QSettings`;
- se agregaron pruebas, ejemplos y un ícono propio.

El motor de `src/core/` deriva directamente de `pipeline.cpp`, `utils.cpp` y la
lógica de ensamblado de `CWinMIPS64Doc` del proyecto original. Si se corrige un
bug en WinMIPS64, conviene revisar si también afecta a QtMips64.

## Decisiones del port

- **Motor separado de la UI.** La lógica de ensamblado y simulación quedó en
  `src/core/simulator.h/.cpp`; las vistas Qt sólo leen el estado y llaman a
  operaciones como `loadFile`, `step`, `stepMulti`, `reset` o `inputChar`.
- **Tipos de ancho fijo.** `WORD32` era `unsigned long` en MFC (64 bits en
  Linux). Ahora se usan `uint8_t`/`uint16_t`/`uint32_t`/`uint64_t`, lo que hace
  que las palabras de instrucción y los registros tengan el tamaño correcto en
  todas las plataformas.
- **Accesos no alineados portables.** El original accedía a memoria con casts
  como `*(WORD32*)&data[i]`. QtMips64 usa `loadRaw`/`storeRaw`, que ensamblan y
  desensamblan little-endian byte a byte, sin problemas de alineación ni de
  aliasing estricto.
- **Archivos de entrada tolerantes.** Se aceptan finales de línea CRLF y BOM
  UTF-8, algo habitual en archivos creados en Windows.
- **Configuración portable.** Las opciones, la geometría, el último directorio
  y el último archivo se guardan con `QSettings`.
- **Locale numérico fijo.** El ensamblador y la visualización de punto flotante
  usan el locale `C`, para que el separador decimal sea siempre `.` aunque el
  sistema esté configurado con coma decimal.
- **Vistas dibujadas a mano.** El código, los registros, la memoria, el
  pipeline, los ciclos y la terminal se dibujan con `QPainter`; no se
  reutilizaron los recursos `.rc` de MFC.

## Visualización de atascos en la vista de ciclos

La vista de ciclos de QtMips64 tiene una diferencia **intencional de
presentación** respecto de WinMIPS64. Los conteos de ciclos, instrucciones y
atascos siguen siendo los de la referencia; solo cambia cómo se etiqueta el
gráfico.

En un atasco de datos, QtMips64 mueve la etiqueta de etapa al final del tramo
para reflejar que la instrucción permanece esperando en esa etapa:

```text
QtMips64:   IF | RAW | RAW | ID | EX | MEM | WB
Referencia: IF | ID  | RAW | RAW | EX | MEM | WB
```

Los atascos de branch, que el original contaba pero no marcaba, ahora se
muestran como `BTS` (Branch Taken Stall) y `BMS` (Branch Misprediction Stall):

```text
IF | ID | RAW | RAW | BMS | EX | MEM | WB
```

Con BTB desactivado no aparece el ciclo de misprediction. Las celdas de IF sin
texto representan esperas de la instrucción en IF, no atascos propios de IF;
el `STALLED` genérico de backpressure no se marca. Tampoco se inventan celdas
RAW: el máximo visible por instrucción es 2.

Esta diferencia está cubierta por `qtmips64_reference_tests`, que compara los
valores numéricos contra el pipeline oficial y no las etiquetas gráficas. Ver
[`tests/README.md`](tests/README.md).

## Diferencias conocidas

- El port mantiene un único programa/documento cargado a la vez. Los paneles
  son vistas de ese mismo estado; no se implementó el manejo de múltiples
  documentos simultáneos.
- La barra de herramientas, la impresión, OLE y las asociaciones de archivos
  de Windows no se portaron. La barra de herramientas ya estaba deshabilitada
  en el original.
- El layout de los paneles se guarda con `QSettings`. La opción
  **Ver → Restaurar vista por defecto** recupera la distribución inicial.
- La ventana de ciclos muestra el histograma de etapas con una columna fija de
  instrucciones y encabezado de ciclos; el desplazamiento horizontal mueve
  solo los ciclos. La vista de Instrucciones no se monta por defecto.
- `docs/` conserva documentación de referencia heredada de WinMIPS64. No es
  documentación específica de la interfaz Qt.

## Ramas del repositorio

- `main`: desarrollo actual de QtMips64.
- `legacy`: versión WinMIPS64 original basada en MFC, conservada como
  referencia histórica. No recibe mantenimiento en esta línea de desarrollo.

## Licencia

QtMips64 se distribuye bajo la **Apache License 2.0**, la misma licencia que
el proyecto original WinMIPS64. El texto completo está en
[`LICENSE`](LICENSE) y las atribuciones en [`NOTICE`](NOTICE).

Las notas de copyright y atribución del proyecto original se conservan en los
archivos fuente derivados y en la documentación.

## Créditos

- **WinMIPS64 original:** Mike Scott (2003-2013) y Andoni Zubimendi
  (2014-2020).
- **QtMips64:** port portable a Qt6 construido sobre el motor y el
  comportamiento de WinMIPS64.

El ícono de QtMips64 (`resources/qtmips64.svg`) es original de este proyecto.
