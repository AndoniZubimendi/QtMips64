; Suma los números de 10 a 1 y muestra el resultado en la terminal.

.data
.text
    daddi   r1, r0, 0       ; acumulador
    daddi   r2, r0, 10      ; contador

loop:
    dadd    r1, r1, r2
    daddi   r2, r2, -1
    bnez    r2, loop

    lui     r3, 1           ; base de MMIO
    sd      r1, 8(r3)       ; mm[8] = resultado (antes de la función)
    daddi   r4, r0, 2       ; función 2: imprimir entero con signo
    sw      r4, 0(r3)
    halt
