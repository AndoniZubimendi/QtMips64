# Diferencias con WinMIPS64

QtMips64 conserva el motor y el lenguaje de WinMIPS64, pero la interfaz y
algunas herramientas son propias del port.

## Interfaz

- Paneles acoplables en lugar de ventanas MDI.
- Perspectivas de trabajo.
- Editor integrado con validación en vivo.
- Tema y layout persistidos con `QSettings`.

## Depuración

- Bitácora de eventos filtrable.
- Máquina del tiempo con snapshots.
- Vistas vinculadas entre código, registros, ciclos y memoria.
- Selección de instrucciones y navegación al productor de un registro.

## Lenguaje

- Etiquetas locales con `.` repetibles por ámbito.
- `.global` corregido: no cambia de sección y verifica el símbolo.
- Parser propio con diagnósticos por línea y columna.

## Distribución

- Windows x64: ZIP portable.
- Linux: paquete Arch en `packaging/arch/`.
- Se evalúa AppImage para una distribución portable futura.
