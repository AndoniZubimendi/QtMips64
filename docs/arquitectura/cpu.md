# CPU y registros

## Registros enteros

Hay 32 registros enteros de 64 bits: `R0`–`R31`.

También se aceptan nombres convencionales:

| Número | Nombre | Uso habitual |
|---|---|---|
| 0 | `$zero` | Constante cero |
| 1 | `$at` | Reservado por el ensamblador |
| 2–3 | `$v0`–`$v1` | Valores de retorno |
| 4–7 | `$a0`–`$a3` | Argumentos |
| 8–15 | `$t0`–`$t7` | Temporales |
| 16–23 | `$s0`–`$s7` | Salvados |
| 24–25 | `$t8`–`$t9` | Temporales |
| 26–27 | `$k0`–`$k1` | Reservados al sistema |
| 28 | `$gp` | Puntero global |
| 29 | `$sp` | Puntero de pila |
| 30 | `$fp` | Puntero de frame |
| 31 | `$ra` | Dirección de retorno |

Se pueden escribir como `r1`, `R1`, `$1`, `$a0`, etc.

## Registros flotantes

Hay 32 registros de punto flotante de 64 bits: `F0`–`F31`.

## Otros registros

- `PC`: contador de programa.
- `fp_cc`: condición de comparación flotante.

## Estado

El procesador puede estar:

- ejecutando;
- detenido por `halt`;
- esperando entrada por terminal.
