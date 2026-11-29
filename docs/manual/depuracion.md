# Depuración

## Registros

El panel de Registros muestra:

- registros enteros `R0`–`R31`;
- registros flotantes `F0`–`F31`;
- el valor actual y el origen del último valor.

Al seleccionar una instrucción en Código o Editor, se resaltan sus registros
fuente y destino.

Un **doble clic** en un registro navega a la instrucción que lo produjo y
resalta el ciclo en el que terminó de escribirse. Para editar el valor, usar
**Ctrl + doble clic**.

## Memoria de Datos

- Muestra la memoria en formato hexadecimal.
- Doble clic permite editar un valor entero; clic derecho, un `double`.
- Al seleccionar una instrucción de carga/almacenamiento, se resalta su
  dirección efectiva si está en memoria de datos.

## Pipeline y Ciclos

- **Pipeline** muestra las etapas activas del ciclo actual.
- **Ciclos** muestra la evolución temporal de cada instrucción.
- Los colores de etapa coinciden entre Código, Editor y Ciclos.
- Las celdas de atasco muestran `Raw`, `Waw`, `War`, `BTS`, `BMS` o
  `Estructura`.

## Vistas vinculadas

- Clic en una instrucción → resalta registros y acceso a memoria.
- Clic en un ciclo → viaja al snapshot de ese ciclo.
- Doble clic en un evento → centra la instrucción y resalta el ciclo.
- Doble clic en un registro → navega al productor.
