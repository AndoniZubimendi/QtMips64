# Ejecución

## Controles

| Acción | Descripción |
|---|---|
| Paso a paso | Ejecuta un ciclo. |
| Multi-ciclo | Ejecuta N ciclos. |
| Ejecutar hasta | Ejecuta continuamente hasta halt, breakpoint o entrada. |
| Detener | Detiene la ejecución continua o cancela la espera de entrada. |
| Resetear MIPS64 | Reinicia CPU y pipeline conservando memoria. |
| Reset completo | Reinicia CPU, pipeline y memoria de datos. |
| Recargar | Vuelve a cargar el último archivo. |

## Estados de la simulación

- **Listo**: programa cargado, sin ejecución activa.
- **Ejecutando**: la simulación continua está en curso.
- **Esperando entrada**: el programa pidió datos por terminal.
- **Finalizada**: se ejecutó `halt` o la simulación se detuvo por una situación
  fatal: dirección de código o datos inválida, acceso desalineado, overflow
  entero, división entera por cero (`UNPREDICTABLE`) o transferencia de control
  en el delay slot cuando está activado.

## Breakpoints

Se marcan con doble clic en la vista de Código o en el editor. La ejecución
continua se detiene al alcanzar una instrucción marcada.

## Entrada por teclado

Cuando el programa espera entrada, el foco pasa a la Terminal. El botón
**Detener** también se habilita en ese estado para cancelar la reanudación
automática.

## Atascos y eventos

Cada ciclo puede generar eventos de atasco. Se pueden consultar en el panel
**Eventos** o en el gráfico de **Ciclos**.
