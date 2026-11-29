# Máquina del tiempo

![Máquina del tiempo](../images/maquina-del-tiempo.png)

*Retroceso de ciclos con el historial visible.*

QtMips64 guarda snapshots del estado del simulador para poder retroceder y
avanzar entre ciclos.

## Controles

- **Retroceder ciclo** (`Shift+F7`).
- **Avanzar ciclo** (`Shift+F8`).
- **Slider de historial** en la barra de estado.
- Indicador `Historial: actual/último`.

## Qué se restaura

- CPU y registros.
- Pipeline.
- Memoria de código y datos.
- Pantalla gráfica.
- Terminal y MMIO.
- Estadísticas e historial visible.
- Bitácora de eventos hasta el ciclo actual.

## Límites

- Se conservan hasta 1.000 snapshots.
- Si se retrocede y se ejecuta un paso nuevo, se descarta el futuro.
- Para ejecuciones muy largas, el historial guarda los últimos ciclos
  disponibles.
