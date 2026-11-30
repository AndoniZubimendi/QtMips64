# Control de flujo

## Saltos incondicionales

```asm
j destino
jal subrutina
jr r31
```

## Branches

```asm
beq r1, r2, igual
bne r1, r2, distinto
beqz r1, es_cero
bnez r1, no_es_cero
```

`beqz` y `bnez` son formas abreviadas de comparar contra `r0`.

## If simple

```asm
    beqz r1, fin
    daddi r2, r0, 1
fin:
    halt
```

## If/else

```asm
    bne r1, r2, else
    daddi r3, r0, 1
    j fin
else:
    daddi r3, r0, 0
fin:
```

## While

```asm
    daddi r1, r0, 10
loop:
    beqz r1, fin
    daddi r1, r1, -1
    j loop
fin:
    halt
```

## Recorrer un arreglo

```asm
.data
tabla: .word 1, 2, 3, 4

.text
    daddi r1, r0, 0       ; índice
    daddi r2, r0, 4       ; cantidad
loop:
    beq r1, r2, fin
    dsll r3, r1, 3        ; índice * 8
    dadd r3, r3, r0
    ld r4, tabla(r3)
    daddi r1, r1, 1
    j loop
fin:
    halt
```

## Delay slot y BTB

Si están habilitados, el comportamiento de los saltos cambia. Para programas
simples conviene dejar delay slot y BTB desactivados hasta comprender el
modelo del pipeline.

Con delay slot activado, `jal` y `jalr` guardan en `$ra` la dirección de la
instrucción posterior al delay slot (`PC+8`). Sin delay slot guardan `PC+4`,
que es la primera instrucción que se ejecuta después del salto.
