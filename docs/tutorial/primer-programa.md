# Primer programa

En este tutorial vamos a escribir, ensamblar y ejecutar un programa mínimo que
imprime un mensaje en la terminal.

## 1. Abrir el editor

Iniciá QtMips64 y seleccioná la pestaña **Editor** en el área central.

![Editor con hola.s](../images/tutorial-editor.png)

*El editor muestra el código fuente y los números de línea.*

## 2. Escribir el programa

Escribí o abrí `examples/hola.s`:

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

## 3. Ensamblar

Presioná **Ensamblar** (`Ctrl+E`).

- Si hay errores, el editor resalta la línea y muestra el mensaje.
- Si no hay errores, la pestaña **Código** muestra el programa ensamblado.

## 4. Ejecutar

Presioná **Ejecutar hasta** (`F4`).

El programa termina con `halt`. La barra de estado muestra los ciclos
ejecutados y el PC final.

## 5. Ver la salida

Abrí la pestaña **Terminal** en el panel derecho.

![Salida por terminal](../images/tutorial-terminal.png)

*La terminal muestra el mensaje impreso por el programa.*

## 6. Observar el estado

Mientras ejecutás, podés mirar:

- **Registros**: valores de `r1`, `r2`, `r3`.
- **Memoria de Datos**: la cadena `msg`.
- **Ciclos**: evolución de las instrucciones.
- **Eventos**: atascos y saltos, si los hay.

Probá ejecutar de nuevo con **Paso a paso** (`F7`) para ver cómo cambia el
pipeline ciclo a ciclo.

## Errores frecuentes

- `No existe esa dirección de datos`: revisar las direcciones de `CONTROL` y
  `DATA`.
- La terminal no muestra nada: confirmar que se escribió el código de función
  en `CONTROL` después de cargar `DATA`.
- El programa no termina: verificar que exista `halt`.
