# Eventos

![Bitácora de eventos](../images/eventos.png)

*Bitácora de eventos y gráfico de ciclos.*

La bitácora de eventos explica qué ocurrió en cada ciclo.

## Columnas

- **Ciclo**
- **Tipo**: `RAW`, `WAW`, `WAR`, `BTS`, `BMS`, `Estructural`, `Error`.
  Algunos errores detienen la simulación: dirección de código o datos inválida,
  acceso desalineado, overflow entero, división entera por cero
  (`UNPREDICTABLE`) y transferencia de control en el delay slot. Otros solo se
  informan y la ejecución continúa, como la lectura de memoria no inicializada
  o la división de punto flotante por cero.
- **Unidad**: ID, EX, ADD, MUL, DIV, MEM.
- **Registro** involucrado.
- **Detalle**.

## Filtros

Se pueden ocultar o mostrar:

- atascos;
- saltos;
- estructurales;
- errores.

## Interacción

Doble clic en un evento:

- centra la instrucción en Código y Editor;
- resalta la celda del ciclo en el gráfico de Ciclos;
- resalta los registros fuente/destino.

Los eventos posteriores al ciclo actual se ocultan cuando se retrocede en el
tiempo. Al ejecutar un paso nuevo, se descarta el futuro del log.
