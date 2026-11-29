# Registros y operandos

## Registros enteros

QtMips64 tiene 32 registros enteros de 64 bits: `R0`–`R31`.

Se pueden escribir de varias formas:

```asm
r1
R1
$1
$a0
$zero
```

Las formas numéricas `r1`/`R1`, `f1`/`F1` y `$1` no distinguen
mayúsculas. Los pseudo-nombres (`$zero`, `$t0`, `$s7`, etc.) se escriben en
minúsculas. Un nombre de registro que no coincida exactamente con una forma
válida produce un error de ensamblado; no se interpreta como `$0`.

Los nombres convencionales son útiles para seguir las convenciones de MIPS:

| Número | Nombre | Uso |
|---|---|---|
| 0 | `$zero` | Constante cero |
| 1 | `$at` | Reservado |
| 2–3 | `$v0`–`$v1` | Retorno de funciones |
| 4–7 | `$a0`–`$a3` | Argumentos |
| 8–15 | `$t0`–`$t7` | Temporales |
| 16–23 | `$s0`–`$s7` | Salvados |
| 24–25 | `$t8`–`$t9` | Temporales |
| 26–27 | `$k0`–`$k1` | Reservados |
| 28 | `$gp` | Puntero global |
| 29 | `$sp` | Puntero de pila |
| 30 | `$fp` | Puntero de frame |
| 31 | `$ra` | Retorno |

## Registros flotantes

Hay 32 registros `F0`–`F31` de 64 bits.

```asm
l.d f2, valor(r0)
add.d f4, f2, f2
s.d f4, resultado(r0)
```

## Inmediatos

```asm
daddi r1, r0, 10
daddi r1, r0, -1
daddi r1, r0, 0x20
```

Los inmediatos de 16 bits se extienden según la instrucción.

## Símbolos y etiquetas

```asm
.data
valor: .word 42

.text
main:
    ld r1, valor(r0)
    bnez r1, main
```

## Memoria

Los operandos de memoria usan la forma:

```asm
offset(registro_base)
```

Ejemplos:

```asm
ld r1, 0(r2)
sd r1, 8(r2)
lw r3, valor(r0)
l.d f2, tabla(r1)
```

## Comentarios

```asm
; comentario con punto y coma
# también con numeral
```
