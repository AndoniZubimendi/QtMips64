# Ejercicios

Ejercicios para practicar el lenguaje y el simulador. Las soluciones son una
posible implementación, no la única.

## 1. Sumar un arreglo

Sumar los elementos de `tabla` y dejar el resultado en `r10`.

```asm
.data
tabla: .word 1, 2, 3, 4, 5

.text
    daddi r4, r0, 0        ; i
    daddi r5, r0, 5        ; cantidad
    daddi r6, r0, tabla    ; base
    daddi r10, r0, 0       ; suma
loop:
    beq r4, r5, fin
    dsll r7, r4, 3
    dadd r7, r7, r6
    ld r8, 0(r7)
    dadd r10, r10, r8
    daddi r4, r4, 1
    j loop
fin:
    halt
```

## 2. Máximo de un arreglo

```asm
.data
tabla: .word 7, 2, 9, 4, 1

.text
    daddi r4, r0, 1
    daddi r5, r0, 5
    daddi r6, r0, tabla
    ld r10, 0(r6)          ; máximo = tabla[0]
loop:
    beq r4, r5, fin
    dsll r7, r4, 3
    dadd r7, r7, r6
    ld r8, 0(r7)
    slt r9, r10, r8
    beqz r9, next
    dadd r10, r0, r8
next:
    daddi r4, r4, 1
    j loop
fin:
    halt
```

## 3. Factorial iterativo

Calcular `5!` en `r10`.

```asm
.text
    daddi r4, r0, 5
    daddi r10, r0, 1
loop:
    beqz r4, fin
    dmul r10, r10, r4
    daddi r4, r4, -1
    j loop
fin:
    halt
```

## 4. Contar caracteres de una cadena

Contar los caracteres de `msg` hasta el terminador.

```asm
.data
msg: .asciiz "QtMips64"

.text
    daddi r1, r0, msg
    daddi r10, r0, 0
loop:
    lbu r2, 0(r1)
    beqz r2, fin
    daddi r10, r10, 1
    daddi r1, r1, 1
    j loop
fin:
    halt
```

## 5. Recorrer una cadena y convertir a mayúsculas

Pista: los caracteres `a`–`z` están en el rango `97`–`122`. Para convertir a
mayúscula, restar `32`.

```asm
.data
msg: .asciiz "hola"

.text
    daddi r1, r0, msg
loop:
    lbu r2, 0(r1)
    beqz r2, fin
    daddi r3, r0, 97
    slt r4, r2, r3
    bnez r4, next
    daddi r3, r0, 122
    slt r4, r3, r2
    bnez r4, next
    daddi r2, r2, -32
    sb r2, 0(r1)
next:
    daddi r1, r1, 1
    j loop
fin:
    halt
```

## 6. Escribir un entero por terminal

Imprimir el valor de `r10` usando la función 1 de la terminal.

```asm
.text
    daddi r10, r0, 123
    lui r1, 1
    lui r2, 1
    daddi r2, r2, 8
    sd r10, 0(r2)
    daddi r3, r0, 1
    sd r3, 0(r1)
    halt
```

## Ejercicios propuestos

- Fibonacci iterativo.
- Búsqueda lineal en un arreglo.
- Ordenamiento por burbuja.
- Potencia entera.
- Conversión de entero a cadena.
- Dibujar una línea en la pantalla gráfica.
