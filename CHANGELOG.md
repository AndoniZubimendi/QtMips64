# Historial de QtMips64

QtMips64 es un port portable a Qt6 de **WinMIPS64**, el simulador creado por
Mike Scott y mantenido por Andoni Zubimendi. El proyecto original está en
<https://github.com/mcarrickscott/WinMIPS64> y su historial se conserva en
[`docs/UPSTREAM-CHANGES.txt`](docs/UPSTREAM-CHANGES.txt).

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
