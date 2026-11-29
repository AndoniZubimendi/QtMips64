# Terminal y gráficos

![Terminal gráfica con Tux](../images/tux.png)

*Dibujo de Tux en la pantalla gráfica de 50×50.*

La Terminal implementa la E/S mapeada en memoria de WinMIPS64.

## Texto

Permite:

- imprimir enteros, caracteres y cadenas;
- leer enteros y caracteres desde el teclado;
- limpiar la pantalla de texto.

## Gráficos

La pantalla gráfica es de **50×50 píxeles**.

- Se adapta al tamaño del panel.
- No se deforma: la celda se calcula como un cuadrado.
- No requiere scroll en modo gráfico.
- El color se interpreta como `COLORREF` de WinMIPS64 (`0x00BBGGRR`).

## Modo de entrada

Cuando el programa pide un carácter, la Terminal recibe el foco. Si se detiene
la ejecución, se cancela la reanudación automática y se puede decidir si
continuar o resetear.
