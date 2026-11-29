# Terminal

## Registros MMIO

La terminal usa dos direcciones de memoria:

| Registro | Dirección |
|---|---|
| `CONTROL` | `0x10000` |
| `DATA` | `0x10008` |

Normalmente se cargan en registros al inicio:

```asm
lui r3, 1          ; 0x10000 = CONTROL
lui r4, 1
daddi r4, r4, 8    ; 0x10008 = DATA
```

## Funciones

| Código | Función |
|---|---|
| 1 | Imprimir entero |
| 2 | Imprimir entero sin signo |
| 3 | Imprimir entero en hexadecimal |
| 4 | Imprimir cadena |
| 5 | Dibujar píxel |
| 6 | Limpiar pantalla de texto |
| 7 | Limpiar pantalla gráfica |
| 8 | Leer teclado modo 1 |
| 9 | Leer teclado modo 2 |

Para ejecutar una función se escribe el código en `CONTROL`.

## Ejemplo

```asm
daddi r1, r0, 42
sd r1, 0(r4)      ; DATA = 42
daddi r1, r0, 1
sd r1, 0(r3)      ; CONTROL = 1 -> imprimir entero
```
