; Escribe una cadena en la terminal mapeada en memoria.
; La función 4 de MMIO imprime la cadena terminada en cero cuya
; dirección está en mm[8].

.data
msg: .asciiz "Hola desde WinMIPS64 Qt!\n"

.text
    lui     r3, 1           ; base de MMIO = 0x10000
    daddi   r2, r0, 0       ; dirección de msg
    sd      r2, 8(r3)       ; mm[8] = puntero (antes de la función)
    daddi   r1, r0, 4       ; función 4: imprimir cadena
    sw      r1, 0(r3)       ; mm[0] = función
    halt
