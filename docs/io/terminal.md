# Terminal

QtMips64 implementa la terminal de WinMIPS64 mediante dos registros mapeados
en memoria.

| Registro | Dirección |
|---|---|
| `CONTROL` | `0x10000` |
| `DATA` | `0x10008` |

Normalmente se cargan sus direcciones al inicio:

```asm
lui r1, 1          ; r1 = 0x10000 (CONTROL)
lui r2, 1
daddi r2, r2, 8    ; r2 = 0x10008 (DATA)
```

Para ejecutar una función:

1. cargar el dato o parámetro en `DATA`;
2. escribir el código de función en `CONTROL`.

El código de `CONTROL` se limpia después de ejecutarse.

## Funciones

| Código | Función | Contenido de `DATA` |
|---|---|---|
| 1 | Imprimir entero sin signo | Valor de 64 bits |
| 2 | Imprimir entero con signo | Valor de 64 bits |
| 3 | Imprimir double | Bits de un `double` |
| 4 | Imprimir cadena | Dirección de una cadena NUL |
| 5 | Dibujar píxel | color + coordenadas |
| 6 | Limpiar texto | — |
| 7 | Limpiar pantalla gráfica | — |
| 8 | Leer línea de teclado | Resultado en `DATA` |
| 9 | Leer un carácter | Resultado en `DATA` |

## Imprimir enteros

```asm
daddi r3, r0, 42
sd r3, 0(r2)       ; DATA = 42
daddi r3, r0, 1    ; función 1
sd r3, 0(r1)       ; CONTROL = 1
```

La función 1 imprime el valor como entero sin signo. La función 2 lo interpreta
como entero con signo.

## Imprimir un double

```asm
l.d f2, valor(r0)
s.d f2, 0(r2)      ; DATA = bits del double
daddi r3, r0, 3
sd r3, 0(r1)       ; CONTROL = 3
```

La salida usa el formato decimal de `printf`.

## Imprimir una cadena

```asm
.data
msg: .asciiz "Hola\n"

.text
daddi r3, r0, msg
sd r3, 0(r2)       ; DATA = dirección de msg
daddi r3, r0, 4
sd r3, 0(r1)       ; CONTROL = 4
```

La cadena debe terminar en cero. La función lee desde la memoria de datos hasta
encontrar el terminador.

## Dibujar un píxel

`DATA` se interpreta así:

| Bytes | Contenido |
|---|---|
| 0–3 | Color `COLORREF` |
| 4 | Coordenada Y |
| 5 | Coordenada X |

```asm
; x = 24, y = 46, color negro
daddi r3, r0, 24
sb r3, 5(r2)       ; X
daddi r3, r0, 46
sb r3, 4(r2)       ; Y
lwu r3, color(r0)
sw r3, 0(r2)       ; color
daddi r3, r0, 5
sd r3, 0(r1)       ; CONTROL = 5
```

El formato de color es `0x00BBGGRR`:

- byte bajo: rojo;
- byte siguiente: verde;
- byte siguiente: azul.

## Limpiar pantallas

- **Función 6**: limpia el texto de la terminal.
- **Función 7**: limpia la pantalla gráfica y desactiva el modo gráfico.

## Leer teclado

### Modo 1: función 8

Espera una línea completa y la interpreta al presionar Enter:

- si contiene `.`, se parsea como `double`;
- si no, se parsea como entero con signo;
- el resultado queda en `DATA` como 64 bits.

### Modo 2: función 9

Espera un carácter. Al presionarlo, guarda su byte en `DATA`.

## Espera de entrada

Mientras la terminal espera entrada:

- la barra de estado lo indica;
- el foco pasa a la Terminal;
- el botón **Detener** se habilita para cancelar la reanudación automática.

Después de escribir, el simulador puede continuar automáticamente o quedar
detenido, según el modo de ejecución.
