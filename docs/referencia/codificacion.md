# Codificación de instrucciones

QtMips64 usa instrucciones de 32 bits, aunque los registros enteros y las
operaciones de datos son de 64 bits.

## Formatos clásicos

### Tipo R

| Campo | Bits |
|---|---|
| `opcode` | 31–26 |
| `rs` | 25–21 |
| `rt` | 20–16 |
| `rd` | 15–11 |
| `shamt` | 10–6 |
| `funct` | 5–0 |

Se usa para operaciones registro-registro, shifts y `jr`/`jalr`.

### Tipo I

| Campo | Bits |
|---|---|
| `opcode` | 31–26 |
| `rs` | 25–21 |
| `rt` | 20–16 |
| `immediate` | 15–0 |

Se usa para cargas, almacenamientos, aritmética inmediata y branches.

### Tipo J

| Campo | Bits |
|---|---|
| `opcode` | 31–26 |
| `target` | 25–0 |

Se usa para `j` y `jal`.

## Punto flotante

Las instrucciones `add.d`, `sub.d`, etc. usan el opcode de COP1 (`0x11`) y un
campo de formato/función. Los registros `fs`, `ft` y `fd` se codifican en los
campos habituales.

## Ejemplos

`daddi r1, r0, 10`:

```text
opcode = 0x18
rs     = 0
rt     = 1
imm    = 10
palabra = 0x6001000A
```

`halt`:

```text
palabra = 0x04000000
```

La vista de Código muestra la palabra de máquina al lado de cada instrucción.

## Referencia

- [`docs/ISET.TXT`](../ISET.TXT): formatos y conjunto de instrucciones heredado.
- `src/core/types.h`: constantes de opcodes y funciones.
- `src/core/instruction_set.h`: tabla de instrucciones del simulador.
