# Lenguaje ensamblador

## Estructura

Un programa típico tiene una sección de datos y una de código:

```asm
.data
mensaje: .asciiz "Hola\n"
valor:   .word 7

.text
main:
    ld r1, valor(r0)
    daddi r2, r0, 1
    halt
```

## Comentarios

Se usa `;` o `#` hasta el final de la línea:

```asm
daddi r1, r0, 10   ; contador
```

## Etiquetas

Una etiqueta marca una dirección:

```asm
loop:
    daddi r1, r1, -1
    bnez r1, loop
```

## Etiquetas locales

Las etiquetas que empiezan con `.` son locales al ámbito de la última etiqueta
global:

```asm
func1:
.loop:
    bnez r1, .loop

func2:
.loop:
    bnez r2, .loop
```

Se pueden repetir en ámbitos distintos. Una etiqueta global repetida produce
error.

## Operandos

- Registros: `r1`, `$a0`, `f2`.
- Inmediatos: `10`, `-1`, `0x20`.
- Símbolos: `valor`, `loop`.
- Memoria: `8(r3)`, `valor(r0)`.

## Directivas

Ver [Directivas](directivas.md) y [Referencia de instrucciones](instrucciones.md).
