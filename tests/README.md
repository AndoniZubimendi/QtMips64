# Pruebas

## `qtmips64_tests`

Pruebas unitarias y de integración del motor:

- ensamblador y directivas de datos;
- aritmética entera y punto flotante;
- memoria, saltos y bucles;
- E/S de terminal, teclado y gráficos;
- resets, breakpoints y opciones de arquitectura;
- conteo de atascos y etiquetas del gráfico de ciclos.

## `qtmips64_reference_tests`

Suite de regresión contra el comportamiento del simulador original. Cada caso
define un programa, una configuración (forwarding, delay slot y BTB) y los
valores esperados de:

- ciclos e instrucciones;
- atascos RAW/WAW/WAR/estructurales;
- branch taken / branch misprediction;
- un registro de control del resultado.

Los valores de referencia se generaron enlazando el `pipeline.cpp` oficial de
<https://github.com/mcarrickscott/WinMIPS64> con el ensamblador y el
`Simulator` de QtMips64, y ejecutando los mismos programas con las mismas
configuraciones. Todos los campos comparados deben coincidir.

La suite incluye programas de `examples/` (`impares`, `factorial`, `gcd`,
`ordenar`, `war`, `stall`, `ilp`, `daxpy` y `hola`) además de casos mínimos
de RAW, WAW/WAR, forwarding, delay slot y BTB.

### Diferencias esperadas

Las siguientes diferencias son deliberadas y no forman parte de la suite de
referencia:

- **Presentación de la UI**: colores, tooltips, disposición de ventanas y
  etiquetas del gráfico de ciclos.
- **Historial gráfico**: los RAW/WAW/WAR/estructurales visibles mueven la
  etiqueta de etapa al final del tramo. Los stalls de branch se muestran como
  `BTS`/`BMS` al inicio del tramo. No se muestra el `STALLED` genérico de
  backpressure ni se inventan celdas RAW.
- **Configuración**: `QSettings` reemplaza `winmips64.ini/.las/.pth`.
- **Extensiones del port**: ventana de instrucciones, gráfico de ciclos
  funcional y edición con entrada decimal/hexadecimal.
- La rama `legacy` contaba un `STALLED` de ID como estructural. QtMips64 sigue
  el comportamiento oficial y no lo cuenta.

Cualquier diferencia en los campos numéricos comparados por
`qtmips64_reference_tests` se considera una regresión.
