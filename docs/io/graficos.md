# Gráficos

## Pantalla

La pantalla gráfica es de **50×50 píxeles**.

- Coordenada `x`: 0 a 49.
- Coordenada `y`: 0 a 49.
- Cada píxel tiene un color de 32 bits.

## Dibujar un píxel

La función 5 usa:

- `DATA+5`: coordenada X.
- `DATA+4`: coordenada Y.
- `DATA` (32 bits): color.

Ejemplo:

```asm
; x = 24, y = 46, color negro
daddi r1, r0, 24
sb r1, 5(r4)
daddi r1, r0, 46
sb r1, 4(r4)
lwu r1, color(r0)
sw r1, 0(r4)
daddi r1, r0, 5
sd r1, 0(r3)
```

## Color

El color usa el formato `COLORREF` de WinMIPS64:

```text
0x00BBGGRR
```

Es decir:

- byte bajo: Rojo;
- byte siguiente: Verde;
- byte siguiente: Azul.

Por eso un color amarillo se escribe:

```asm
color: .byte 255, 255, 0, 0
```

## Visualización

La grilla se adapta al tamaño del panel y mantiene celdas cuadradas. No se
deforma y no requiere scroll en modo gráfico.
