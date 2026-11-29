# Interfaz

![Ventana principal de QtMips64](../images/interfaz-principal.png)

*Ventana principal con un programa cargado.*

QtMips64 usa una ventana principal con un área central y paneles acoplables.

## Área central

El área central tiene dos pestañas:

- **Código**: vista del programa ensamblado, con direcciones, código máquina,
  breakpoints y colores del pipeline.
- **Editor**: editor de código fuente con resaltado de sintaxis, números de
  línea y validación mientras se escribe.

## Barra de herramientas

Contiene las acciones principales:

- Abrir, Guardar, Ensamblar.
- Retroceder ciclo, Paso a paso, Avanzar ciclo, Multi-ciclo.
- Ejecutar hasta, Detener.
- Resetear MIPS64.

## Barra de estado

Muestra:

- mensaje de estado de la simulación;
- posición del historial (`Historial: actual/último`);
- slider de historial (máquina del tiempo);
- ciclos ejecutados y PC actual.

## Menús

- **Archivo**: abrir, guardar, resetear, recargar, salir.
- **Ejecutar**: control de la simulación.
- **Configuración**: arquitectura, multi-paso, forwarding, BTB, delay slot y
  nombres de registros.
- **Ver**: paneles, perspectivas y restauración del layout.
- **Ayuda**: información del proyecto.
