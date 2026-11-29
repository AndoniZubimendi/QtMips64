# Ejemplos comentados

## Hola mundo

```asm
.data
msg: .asciiz "Hola desde QtMips64\n"

.text
main:
    lui r1, 1
    lui r2, 1
    daddi r2, r2, 8
    daddi r3, r0, 4
    sd r3, 0(r1)
    daddi r3, r0, msg
    sd r3, 0(r2)
    halt
```

## Suma de dos números

```asm
.data
a: .word 5
b: .word 7

.text
    ld r1, a(r0)
    ld r2, b(r0)
    dadd r3, r1, r2
    sd r3, a(r0)
    halt
```

## Bucle con contador

```asm
.text
    daddi r1, r0, 5
loop:
    daddi r1, r1, -1
    bnez r1, loop
    halt
```

## Etiquetas locales

```asm
.text
func1:
.loop:
    daddi r1, r1, -1
    bnez r1, .loop
    jr ra

func2:
.loop:
    daddi r2, r2, -1
    bnez r2, .loop
    jr ra
```

## Gráficos

Ver [Terminal y gráficos](../io/graficos.md) y el ejemplo
[`tux.s`](https://github.com/AndoniZubimendi/QtMips64/blob/main/examples/tux.s).

## Más ejemplos

En `examples/` hay programas listos para ejecutar:

- `hola.s`
- `suma.s`
- `eco.s`
- `factorial.s`
- `gcd.s`
- `ordenar.s`
- `war.s`
- `stall.s`
- `daxpy.s`
- `terminal.s`
- `tux.s`
