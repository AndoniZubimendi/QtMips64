# Set de instrucciones

La fuente editable del set de instrucciones de QtMips64 está en
[`instrucciones.yaml`](instrucciones.yaml). El PDF se genera con XeLaTeX a
partir de ese archivo:

```sh
./docs/build-iset.sh
```

La salida queda en `site/QtMips64-set-instr.pdf`. Ese PDF se incluye en los
paquetes de release junto con el manual. El PDF histórico de WinMIPS64 se
conserva sin cambios en
[`../UPSTREAM-set-instr-mips64.pdf`](../UPSTREAM-set-instr-mips64.pdf).

## Estructura del YAML

```yaml
title: ...
footer: ...
sections:
  - title: Nombre de la sección
    rows:
      - mnemonic: dadd
        syntax: rd, rf, rg
        description: Suma rf con rg, dejando el resultado en rd
```

Los nombres de registros (`rd`, `rf`, `fd`, etc.), `Inm`, `N`, `offN`, `FP` y
los mnemónicos se formatean automáticamente en el PDF. No hace falta escribir
marcado LaTeX en las descripciones.

## Formato

- Página de 8,5 × 14 pulgadas, una sola página.
- Título centrado y secciones con barra negra.
- Tipografías TeX Gyre Termes, Heros y Cursor, incluidas en TeX Live.
- La tabla se genera desde los datos; no se edita el PDF a mano.
