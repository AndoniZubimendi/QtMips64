# Memoria y pila

## Memoria de datos

La memoria de datos se direcciona por bytes y es little-endian. El tamaño se
configura desde **Configuración → Arquitectura**.

```asm
.data
a:      .word 10
b:      .byte 1, 2, 3, 4
texto:  .asciiz "Hola"
buffer: .space 64
```

Cada `.word` ocupa 8 bytes. Un arreglo de `N` words ocupa `N * 8` bytes.

## Arreglos

Para acceder al elemento `i` de un arreglo de words:

```asm
dsll r5, r4, 3       ; r5 = i * 8
dadd r5, r5, r6      ; r5 = base + i*8
ld r7, 0(r5)
```

Ejemplo completo:

```asm
.data
tabla: .word 10, 20, 30, 40

.text
    daddi r4, r0, 0       ; i = 0
    daddi r6, r0, tabla   ; base
    daddi r8, r0, 4       ; cantidad
loop:
    beq r4, r8, fin
    dsll r5, r4, 3
    dadd r5, r5, r6
    ld r7, 0(r5)
    daddi r4, r4, 1
    j loop
fin:
    halt
```

## Cadenas

`.asciiz` agrega un byte cero al final:

```asm
msg: .asciiz "Hola"
```

Para recorrer una cadena:

```asm
    daddi r1, r0, msg
loop:
    lbu r2, 0(r1)
    beqz r2, fin
    daddi r1, r1, 1
    j loop
fin:
```

## Pila

La pila no se inicializa automáticamente. El programa debe cargar `$sp` con una
dirección válida, normalmente cerca del final de la memoria de datos.

```asm
.text
main:
    lui sp, 1          ; ajustar según el tamaño de memoria configurado
    ; ...
```

La pila crece hacia direcciones menores.

## Convención de llamadas

Convención sugerida para programas didácticos:

| Registro | Uso |
|---|---|
| `$a0`–`$a3` | Argumentos |
| `$v0`–`$v1` | Resultado |
| `$t0`–`$t9` | Temporales, no preservados |
| `$s0`–`$s7` | Salvados por la subrutina |
| `$ra` | Dirección de retorno |
| `$sp` | Puntero de pila |
| `$fp` | Puntero de frame |

## Frame de pila

```asm
funcion:
    daddi sp, sp, -32
    sd ra, 0(sp)
    sd s0, 8(sp)
    sd s1, 16(sp)

    ; ... cuerpo ...

    ld ra, 0(sp)
    ld s0, 8(sp)
    ld s1, 16(sp)
    daddi sp, sp, 32
    jr ra
```

Mantener el frame alineado a 8 bytes simplifica los accesos con `ld`/`sd`.

## Recursión

Para recursión hay que guardar `$ra` y los argumentos que se necesiten en cada
llamada. Ver el ejemplo `examples/factorial.s`.
