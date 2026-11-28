; Lee un entero desde la terminal y lo vuelve a imprimir.
; La función 8 espera un entero terminado en Enter.

.data
.text
    lui     r3, 1           ; base de MMIO
    daddi   r1, r0, 8       ; función 8: leer entero por teclado
    sw      r1, 0(r3)

    ld      r4, 8(r3)       ; valor ingresado

    sd      r4, 8(r3)       ; mm[8] = valor (antes de la función)
    daddi   r1, r0, 2       ; función 2: imprimir entero con signo
    sw      r1, 0(r3)
    halt
