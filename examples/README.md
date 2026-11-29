# Ejemplos

Programas de ejemplo para QtMips64. Varios provienen de WinMIPS64 y otros son
ejemplos mínimos del port.

- `hola.s`: salida de texto por la terminal MMIO.
- `suma.s`: bucle sencillo y salida de un entero.
- `eco.s`: lectura de un entero por teclado y eco.
- `impares.s`: suma los números impares de un arreglo; usado por la suite de
  referencia para atascos RAW y branch prediction.
- `factorial.s`: recursión, pila y multiplicación.
- `gcd.s`: cálculo del máximo común divisor.
- `ordenar.s`: ordenamiento por inserción sobre un arreglo.
- `hailstone.s`: secuencia de Collatz/Hailstone.
- `war.s`: ejemplo de riesgo WAR entre instrucciones de punto flotante.
- `stall.s`: ejemplo de atascos de datos.
- `ilp.s`: paralelismo a nivel de instrucciones.
- `daxpy.s`: operación vectorial DAXPY con punto flotante.
- `terminal.s`: ejemplo completo de E/S de terminal y gráficos; espera
  interacción del usuario.
- `tux.s`: dibujo de Tux usando la pantalla gráfica de 50×50.

Desde la raíz del repositorio:

```sh
./build/qtmips64 examples/factorial.s
```

Los casos usados por `qtmips64_reference_tests` están documentados en
[`tests/README.md`](../tests/README.md).
