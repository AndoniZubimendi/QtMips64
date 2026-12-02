# Mensajes de error

## Ensamblado

| Mensaje | Causa probable |
|---|---|
| `No se pudo abrir el archivo` | Ruta inexistente o sin permisos |
| `Error en línea N` | Error sintáctico o de operandos |
| `Instrucción desconocida` | Mnemónico no soportado |
| `etiqueta duplicada` | Etiqueta global repetida |
| `se esperaba un inmediato` | Operando de tipo incorrecto |
| `símbolo global no definido` | `.global` apunta a un símbolo inexistente |

## Ejecución

Los errores marcados como **fatal** detienen la simulación. La instrucción que
provoca el error no escribe su registro destino ni la memoria. Los errores
marcados como **evento** se registran en la bitácora, pero la ejecución
continúa.

| Mensaje | Causa | Efecto |
|---|---|---|
| `No existe esa dirección de código` | PC fuera de la memoria de código | Fatal |
| `No existe esa dirección de datos` | Acceso fuera de la memoria de datos | Fatal |
| `Memoria no inicializada` | Lectura de una dirección sin escribir | Evento; continúa |
| `Desbordamiento de número entero` | `dadd`/`daddi`/`dsub` con resultado fuera de rango | Fatal |
| `División entera por cero (UNPREDICTABLE)` | `ddiv`/`ddivu` con divisor cero | Fatal |
| `División FP por cero` | `div.d` con divisor cero | Evento; resultado IEEE y continúa |
| `LOAD/STORE de memoria mal alineado` | Acceso no alineado | Fatal |
| `Transferencia de control en delay slot (UNPREDICTABLE)` | Branch, `j`, `jal`, `jr`, `jalr`, `beqz`/`bnez` o branch FP en el delay slot, con delay slot activado | Fatal |

## Terminal

| Situación | Solución |
|---|---|
| Espera entrada y no continúa | Escribir en la Terminal o usar Detener |
| Los colores no coinciden | Verificar formato `COLORREF` |
| La grilla no entra | Agrandar el panel; la grilla se adapta |
