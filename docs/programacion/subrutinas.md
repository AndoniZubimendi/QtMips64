# Subrutinas

## Llamada y retorno

```asm
    jal funcion
    halt

funcion:
    daddi r1, r0, 42
    jr r31
```

`jal` guarda la dirección de retorno en `$ra` (`r31`).

## Convención básica

Una convención simple para programas educativos:

- argumentos en `$a0`–`$a3`;
- resultado en `$v0`;
- registros `$s0`–`$s7` preservados por la subrutina;
- `$ra` guarda el retorno.

## Ejemplo: suma

```asm
.text
main:
    daddi a0, r0, 5
    daddi a1, r0, 7
    jal sumar
    halt

sumar:
    dadd v0, a0, a1
    jr ra
```

## Subrutinas anidadas y pila

Si una subrutina llama a otra, hay que preservar `$ra`.

```asm
funcion:
    daddi sp, sp, -16
    sd ra, 0(sp)
    jal otra
    ld ra, 0(sp)
    daddi sp, sp, 16
    jr ra
```

Recordar que la pila crece hacia direcciones menores y que `sd`/`ld` operan
sobre 8 bytes.
