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

| Mensaje | Causa |
|---|---|
| `No existe esa dirección de código` | PC fuera de la memoria de código |
| `No existe esa dirección de datos` | Acceso fuera de la memoria de datos |
| `Memoria no inicializada` | Lectura de una dirección sin escribir |
| `Desbordamiento de número entero` | Resultado fuera de rango |
| `División por Cero` | `ddiv`/`ddivu` con divisor cero |
| `LOAD/STORE de memoria mal alineado` | Acceso no alineado |
| `Transferencia de control en delay slot (UNPREDICTABLE)` | Branch, `j`, `jal`, `jr`, `jalr`, `beqz`/`bnez` o branch FP en el delay slot, con delay slot activado |

## Terminal

| Situación | Solución |
|---|---|
| Espera entrada y no continúa | Escribir en la Terminal o usar Detener |
| Los colores no coinciden | Verificar formato `COLORREF` |
| La grilla no entra | Agrandar el panel; la grilla se adapta |
