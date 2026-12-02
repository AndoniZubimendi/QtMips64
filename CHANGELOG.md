# Historial de QtMips64

QtMips64 es un port portable a Qt6 de **WinMIPS64**, el simulador creado por
Mike Scott y mantenido por Andoni Zubimendi. El proyecto original está en
<https://github.com/mcarrickscott/WinMIPS64> y su historial se conserva en
[`docs/UPSTREAM-CHANGES.txt`](docs/UPSTREAM-CHANGES.txt).

## 1.5.0

### Instrucciones

- Se agregó `nor rd, rs, rt` (NOR lógico de 64 bits).

### Delay slot y errores de ejecución

- Con delay slot activado se detecta y detiene una transferencia de control
  dentro del delay slot de otra instrucción, en lugar de dejar el resultado
  librado al pipeline (`UNPREDICTABLE`).
- El evento de error correspondiente se muestra en la bitácora y en la barra de
  estado.
- `halt` en el delay slot sigue siendo válido y termina la ejecución.
- Los errores fatales de ejecución ahora detienen la simulación y evitan que la
  instrucción faulting escriba su destino: overflow entero, acceso desalineado y
  dirección de datos inválida.
- La división entera por cero se reporta como `UNPREDICTABLE` y detiene la
  simulación. La división de punto flotante por cero se informa como evento,
  produce el resultado IEEE correspondiente y continúa.
- La lectura de memoria no inicializada sigue siendo un evento no fatal.
- La barra de estado y la bitácora usan nombres convencionales de registros
  (`$t0`, `$ra`, etc.) en lugar de `R<n>`.

### Documentación y empaquetado

- Nuevo set de instrucciones editable en
  `docs/iset/instrucciones.yaml`, con generación repetible del PDF mediante
  XeLaTeX.
- Corrección de erratas del set heredado y agregado de `nor`.
- El manual y el set de instrucciones en PDF se incluyen en el ZIP de Windows,
  en `/usr/share/doc/qtmips64/` en los paquetes Linux y dentro del bundle de
  macOS.
- El flujo de documentación genera y publica ambos PDFs.
- Releases Linux (`.deb`, `.rpm`, `.pkg.tar.zst`) y macOS (`.dmg`) con
  `SHA256SUMS.txt`.

## 1.4.0

### Internacionalización

- Normalización del idioma fuente a inglés.
- Soporte de traducciones con Qt6 (`QTranslator`, `.ts`/`.qm`), con español incluido.
- Menú Configuración → Idioma para elegir entre inglés y español (aplica al reiniciar).
- Mensajes del core en inglés canónico; las traducciones viven solo en la capa de UI.
- Target `check_translations` y guía para traductores en `docs/I18N.md`.

### Correcciones

- Caracterización correcta de atascos RAW en stores de punto flotante.
- `jal` y `jalr` enlazan a PC+8 cuando hay delay slot.
- Detección de WAW entre `dmul` y `load`.
- Validación estricta de nombres de registros.

### Empaquetado y documentación

- Empaquetado Linux (`.deb`, `.rpm`, `.pkg.tar.zst`) con `nfpm` y layout FHS.
- Target `package-local` para generar el layout de release.
- Sitio de documentación, manuales y generación de PDF.
- Enlace a la documentación publicada desde el README.

## 1.3.0

### Interfaz

- Reemplazo del MDI por paneles acoplables (`QDockWidget`), con layout
  persistente y menú Ver para mostrar u ocultar cada panel.
- Perspectivas de trabajo: Edición, Simulación, Pipeline, Entrada/Salida y
  Completa, con opción de restaurar la vista por defecto.
- Código y Editor comparten el área central en pestañas.
- Terminal y Pipeline comparten pestañas; Ciclos queda en el panel inferior.
- La vista de Instrucciones se retiró del layout.
- Barra de herramientas con `objectName` para guardar correctamente el layout.

### Depuración

- Bitácora de eventos con filtros por atascos, saltos, estructurales y errores.
- Cada evento guarda ciclo, instrucción, unidad y registro involucrado.
- Doble clic en un evento centra la instrucción y resalta el ciclo.
- Máquina del tiempo: snapshots por ciclo, retroceso/avance con Shift+F7 y
  Shift+F8, indicador de historial y slider para navegar ciclos.
- El historial se limita a 1.000 snapshots y descarta el futuro al ejecutar un
  paso nuevo después de retroceder.
- Vistas vinculadas: seleccionar una instrucción resalta registros fuente y
  destino, y su acceso a memoria si corresponde.
- Doble clic en un registro navega a la instrucción que lo produjo; Ctrl+doble
  clic conserva la edición del valor.
- Clic en una columna de Ciclos viaja al snapshot correspondiente.
- Unificación de la numeración de ciclos entre Ciclos, Código, Editor,
  Pipeline y la bitácora.
- El gráfico de Ciclos muestra la instrucción completa, comienza en 1 y no
  incluye columnas futuras vacías.

### Terminal y ejemplos

- La grilla gráfica de 50×50 se adapta al tamaño del panel sin deformarse ni
  requerir scroll.
- Los colores de la terminal se interpretan con el formato `COLORREF` de
  WinMIPS64 (`0x00BBGGRR`).
- Se agregó `examples/tux.s`, con el dibujo de Tux, normalizado a UTF-8.

### Correcciones

- El botón Detener ahora se habilita mientras la simulación espera entrada.
- El resaltado de sintaxis reconoce directivas con números como `.word32`.
- Corregido el recorte del EventLog al retroceder y ejecutar un paso nuevo.
- Corregidos los desfases entre ciclos mostrados, eventos y etapas del pipeline.

### Pruebas y empaquetado

- Nuevos tests de máquina del tiempo, mapeo de ciclos, visibilidad de filas del
  historial, EventLog con retroceso y productor de registros.
- Empaquetado inicial para Arch Linux en `packaging/arch/` (`PKGBUILD`,
  `.SRCINFO` y entrada de escritorio).

## 1.2.0

- Editor de código integrado en el MDI, con carga y guardado de archivos,
  números de línea, resaltado de sintaxis MIPS64 y breakpoints.
- Resaltado de las líneas del cauce en el editor durante la ejecución y
  validación de errores mientras se escribe.
- Barra de herramientas fija con iconos para abrir, guardar, ensamblar,
  ejecutar, detener y resetear.
- Nuevo front-end del ensamblador: lexer, parser de líneas y validador con
  diagnósticos por línea y columna.
- Ensamblado a partir del AST, con una única ruta de parseo activa.
- Etiquetas locales con punto (`.loop`) repetibles por ámbito de etiqueta
  global, y detección de etiquetas globales duplicadas.
- Corrección de la directiva `.global`, que ya no cambia la sección de datos y
  verifica que el símbolo exista.
- Soporte de números flotantes en el lexer para directivas `.double`.

## 1.1.0

- Primera release portable para Windows x64, distribuida como ZIP sin
  instalador, con runtime MSVC y traducciones incluidas.
- Vista de ciclos con columna fija de instrucciones y encabezado de ciclos;
  el scroll horizontal mueve solo los ciclos.
- Visualización de atascos RAW/WAW/WAR/estructurales y de branch stalls
  (`BTS`/`BMS`) en el gráfico de ciclos.
- Suite de regresión contra el pipeline oficial de WinMIPS64.
- Ejemplos curados y renombrados.
- Edición de registros enteros en decimal o hexadecimal y tooltips de
  registros.

## 1.0.0

- Primer port estable a Qt 6/C++17.
- Interfaz MDI con ventanas de código, registros, memoria de datos, pipeline,
  ciclos, estadísticas, instrucciones y terminal.
- Ensamblador, pipeline, breakpoints, E/S MMIO y gráficos portados desde
  WinMIPS64 1.60.
- Tipos de ancho fijo y accesos a memoria little-endian portables.
- Carga de archivos con CRLF y BOM UTF-8.
- Configuración mediante `QSettings`.
- Pruebas automáticas del motor, ejemplos y documentación de referencia.
- Nuevo nombre, estructura e ícono propios de QtMips64.
- Licencia Apache 2.0, la misma del proyecto original WinMIPS64.
