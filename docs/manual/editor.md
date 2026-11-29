# Editor

![Editor integrado](../images/editor.png)

*Editor con resaltado de sintaxis y números de línea.*

El editor permite escribir y modificar programas `.s` sin salir del simulador.

## Abrir y guardar

- **Abrir** carga un archivo en el editor y lo ensambla.
- **Guardar** escribe el contenido actual en disco.
- Si el archivo no tiene ruta, se pide una ubicación.

## Ensamblar

**Ensamblar** procesa el texto actual del editor:

- si hay errores, se muestra un mensaje y se resalta la línea problemática;
- si no hay errores, se actualiza la vista de Código y el simulador queda
  listo para ejecutar.

## Resaltado y validación

- Resaltado de mnemónicos, registros, números, etiquetas, directivas y
  comentarios.
- Validación con retardo mientras se escribe; los errores aparecen en la barra
  de estado y en la línea correspondiente.
- Números de línea en el margen.

## Breakpoints

Doble clic en una línea del editor alterna un breakpoint en la instrucción
correspondiente.

## Edición durante la ejecución

Mientras hay una simulación en curso, el editor queda en modo lectura. Para
editar hay que detener la ejecución o resetear.
