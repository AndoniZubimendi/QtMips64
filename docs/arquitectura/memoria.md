# Memoria

QtMips64 separa memoria de código y memoria de datos. El tamaño se configura
desde **Configuración → Arquitectura**.

## Memoria de código

- Contiene las instrucciones ensambladas.
- Las instrucciones se alinean a 4 bytes.
- El PC direcciona bytes dentro de esta memoria.

## Memoria de datos

- Contiene variables, cadenas y estructuras.
- Se direcciona por bytes.
- La terminal MMIO usa direcciones reservadas dentro del espacio de datos.

## Endianness

La memoria es **little-endian**. Esto es importante al escribir colores o
valores multibyte con `.byte` y `lwu`.

## Pantalla gráfica

La pantalla de 50×50 píxeles es memoria mapeada. No forma parte de la memoria
de datos normal, pero se accede a través de los registros MMIO de la terminal.
