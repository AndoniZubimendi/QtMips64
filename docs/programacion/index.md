# Programación en QtMips64

Esta sección explica cómo escribir programas en ensamblador para QtMips64.

## Recorrido recomendado

1. [Lenguaje ensamblador](ensamblador.md)
2. [Registros y operandos](registros-y-operandos.md)
3. [Directivas](directivas.md)
4. [Instrucciones](instrucciones.md)
5. [Control de flujo](control-de-flujo.md)
6. [Subrutinas](subrutinas.md)
7. [Punto flotante](punto-flotante.md)
8. [Ejemplos comentados](ejemplos.md)

## Primer programa

```asm
.data
msg: .asciiz "Hola desde QtMips64\n"

.text
main:
    lui r1, 1          ; CONTROL = 0x10000
    lui r2, 1
    daddi r2, r2, 8    ; DATA = 0x10008

    daddi r3, r0, 4    ; función 4: imprimir cadena
    sd r3, 0(r1)       ; CONTROL = 4
    daddi r3, r0, msg  ; dirección de la cadena
    sd r3, 0(r2)       ; DATA = dirección
    halt
```

Para ejecutarlo:

1. Abrir el archivo en el editor.
2. Presionar **Ensamblar**.
3. Ejecutar con **Paso a paso** o **Ejecutar hasta**.
