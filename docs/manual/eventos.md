# Eventos

![Bitácora de eventos](../images/eventos.png)

*Bitácora de eventos y gráfico de ciclos.*

La bitácora de eventos explica qué ocurrió en cada ciclo.

## Columnas

- **Ciclo**
- **Tipo**: `RAW`, `WAW`, `WAR`, `BTS`, `BMS`, `Estructural`, `Error`.
  Entre los errores de ejecución se incluye la transferencia de control en el
  delay slot (`UNPREDICTABLE`), que detiene la simulación.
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
