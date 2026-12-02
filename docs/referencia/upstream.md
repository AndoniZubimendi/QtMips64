# Documentación de referencia

Estos documentos describen el conjunto de instrucciones y el modelo de
pipeline que QtMips64 hereda de **WinMIPS64**, el simulador original de Mike
Scott (con mantenimiento posterior de Andoni Zubimendi).

- [`ISET.TXT`](../ISET.TXT): directivas del ensamblador e instrucciones soportadas.
- [`PIPELINE.TXT`](../PIPELINE.TXT): criterios de simulación del pipeline.
- [`UPSTREAM-set-instr-mips64.pdf`](../UPSTREAM-set-instr-mips64.pdf): copia de la
  referencia original del conjunto de instrucciones de WinMIPS64.
- [`UPSTREAM-CHANGES.txt`](../UPSTREAM-CHANGES.txt): historial del proyecto
  original WinMIPS64.

El set de instrucciones propio de QtMips64 se mantiene en
[`iset/instrucciones.yaml`](../iset/instrucciones.yaml) y se genera como PDF con
`./docs/build-iset.sh`. La fuente YAML es la que se edita; el PDF no se modifica
a mano.

El texto se conserva como documentación de referencia del comportamiento
heredado. La interfaz y el motor portables de QtMips64 están documentados en
el `README.md` principal.
