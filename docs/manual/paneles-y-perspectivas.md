# Paneles y perspectivas

![Layout por defecto](../images/interfaz-principal.png)

*Distribución inicial de paneles.*

## Paneles

QtMips64 organiza las vistas en paneles acoplables:

- **Registros**: registros enteros y de punto flotante.
- **Memoria de Datos**: contenido de la memoria de datos.
- **Estadísticas**: ciclos, instrucciones, CPI y atascos.
- **Ciclos**: diagrama temporal de etapas por instrucción.
- **Pipeline**: diagrama esquemático de las etapas activas.
- **Eventos**: bitácora de atascos, saltos y errores.
- **Terminal**: salida de texto, entrada por teclado y gráficos.

Los paneles se pueden mover, redimensionar, cerrar y volver a abrir desde el
menú **Ver**.

## Perspectivas

El menú **Ver → Diseño** ofrece distribuciones predefinidas:

- **Edición**: editor central y terminal.
- **Simulación**: código, registros, memoria y ciclos.
- **Pipeline**: ciclos, pipeline y estadísticas.
- **Entrada/Salida**: terminal, registros y memoria.
- **Completa**: todos los paneles principales.

La opción **Restaurar vista por defecto** recupera el layout inicial.

## Persistencia

El layout se guarda automáticamente en `QSettings` y se restaura al volver a
abrir la aplicación.
