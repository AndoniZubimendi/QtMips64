# Instrucciones

Esta página resume la sintaxis. La referencia completa heredada está en
[`docs/ISET.TXT`](../ISET.TXT).

## Carga y almacenamiento

| Instrucción | Sintaxis | Descripción |
|---|---|---|
| `lb` | `lb rt, offset(rs)` | Carga byte con signo |
| `lbu` | `lbu rt, offset(rs)` | Carga byte sin signo |
| `lh` | `lh rt, offset(rs)` | Carga halfword con signo |
| `lhu` | `lhu rt, offset(rs)` | Carga halfword sin signo |
| `lw` | `lw rt, offset(rs)` | Carga word con signo |
| `lwu` | `lwu rt, offset(rs)` | Carga word sin signo |
| `ld` | `ld rt, offset(rs)` | Carga doubleword |
| `sb` | `sb rt, offset(rs)` | Almacena byte |
| `sh` | `sh rt, offset(rs)` | Almacena halfword |
| `sw` | `sw rt, offset(rs)` | Almacena word |
| `sd` | `sd rt, offset(rs)` | Almacena doubleword |
| `l.d` | `l.d ft, offset(rs)` | Carga double FP |
| `s.d` | `s.d ft, offset(rs)` | Almacena double FP |

## Aritmética inmediata

| Instrucción | Sintaxis |
|---|---|
| `daddi` | `daddi rt, rs, imm` |
| `daddui` | `daddui rt, rs, imm` |
| `andi` | `andi rt, rs, imm` |
| `ori` | `ori rt, rs, imm` |
| `xori` | `xori rt, rs, imm` |
| `lui` | `lui rt, imm` |
| `slti` | `slti rt, rs, imm` |
| `sltiu` | `sltiu rt, rs, imm` |

## Aritmética registro-registro

`dadd`, `daddu`, `dsub`, `dsubu`, `dmul`, `dmulu`, `ddiv`, `ddivu`, `and`,
`or`, `xor`, `slt`, `sltu`.

## Saltos

| Instrucción | Sintaxis |
|---|---|
| `j` | `j etiqueta` |
| `jal` | `jal etiqueta` |
| `jr` | `jr rs` |
| `jalr` | `jalr rs` |
| `beq` | `beq rt, rs, etiqueta` |
| `bne` | `bne rt, rs, etiqueta` |
| `beqz` | `beqz rt, etiqueta` |
| `bnez` | `bnez rt, etiqueta` |

## Punto flotante

`add.d`, `sub.d`, `mul.d`, `div.d`, `mov.d`, `cvt.d.l`, `cvt.l.d`, `c.lt.d`,
`c.le.d`, `c.eq.d`, `mtc1`, `mfc1`.

## Control

| Instrucción | Descripción |
|---|---|
| `nop` | No hace nada |
| `halt` | Finaliza la simulación |
