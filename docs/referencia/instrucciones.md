# Instrucciones

Referencia de las instrucciones soportadas por QtMips64. La sintaxis usa
`rt`/`rd`/`rs` para registros enteros, `ft`/`fd`/`fs` para flotantes e `imm`
para un inmediato o símbolo.

La referencia heredada completa está en
[`docs/ISET.TXT`](../ISET.TXT).

## Carga y almacenamiento

| Instrucción | Sintaxis | Descripción |
|---|---|---|
| `lb` | `lb rt, offset(rs)` | Carga un byte con signo |
| `lbu` | `lbu rt, offset(rs)` | Carga un byte sin signo |
| `lh` | `lh rt, offset(rs)` | Carga un halfword con signo |
| `lhu` | `lhu rt, offset(rs)` | Carga un halfword sin signo |
| `lw` | `lw rt, offset(rs)` | Carga un word con signo |
| `lwu` | `lwu rt, offset(rs)` | Carga un word sin signo |
| `ld` | `ld rt, offset(rs)` | Carga un doubleword |
| `sb` | `sb rt, offset(rs)` | Almacena un byte |
| `sh` | `sh rt, offset(rs)` | Almacena un halfword |
| `sw` | `sw rt, offset(rs)` | Almacena un word |
| `sd` | `sd rt, offset(rs)` | Almacena un doubleword |
| `l.d` | `l.d ft, offset(rs)` | Carga un double en registro FP |
| `s.d` | `s.d ft, offset(rs)` | Almacena un double desde registro FP |

## Aritmética inmediata

| Instrucción | Sintaxis | Descripción |
|---|---|---|
| `daddi` | `daddi rt, rs, imm` | Suma inmediata con signo |
| `daddui` | `daddui rt, rs, imm` | Suma inmediata sin signo |
| `andi` | `andi rt, rs, imm` | AND inmediato |
| `ori` | `ori rt, rs, imm` | OR inmediato |
| `xori` | `xori rt, rs, imm` | XOR inmediato |
| `lui` | `lui rt, imm` | Carga inmediato en la parte alta |
| `slti` | `slti rt, rs, imm` | Set on less than con signo |
| `sltiu` | `sltiu rt, rs, imm` | Set on less than sin signo |

## Saltos y branches

| Instrucción | Sintaxis | Descripción |
|---|---|---|
| `j` | `j etiqueta` | Salto incondicional |
| `jal` | `jal etiqueta` | Salto con enlace; guarda `$ra` |
| `jr` | `jr rs` | Salto a registro |
| `jalr` | `jalr rs` | Salto a registro con enlace |
| `beq` | `beq rs, rt, etiqueta` | Salta si son iguales |
| `bne` | `bne rs, rt, etiqueta` | Salta si son distintos |
| `beqz` | `beqz rt, etiqueta` | Salta si el registro es cero |
| `bnez` | `bnez rt, etiqueta` | Salta si el registro no es cero |
| `bc1f` | `bc1f etiqueta` | Salta si la condición FP es falsa |
| `bc1t` | `bc1t etiqueta` | Salta si la condición FP es verdadera |

## Desplazamientos

| Instrucción | Sintaxis | Descripción |
|---|---|---|
| `dsll` | `dsll rd, rs, sa` | Shift left lógico |
| `dsrl` | `dsrl rd, rs, sa` | Shift right lógico |
| `dsra` | `dsra rd, rs, sa` | Shift right aritmético |
| `dsllv` | `dsllv rd, rs, rt` | Shift left por registro |
| `dsrlv` | `dsrlv rd, rs, rt` | Shift right lógico por registro |
| `dsrav` | `dsrav rd, rs, rt` | Shift right aritmético por registro |

## Lógicas y aritmética entera

| Instrucción | Sintaxis | Descripción |
|---|---|---|
| `dadd` | `dadd rd, rs, rt` | Suma con signo |
| `daddu` | `daddu rd, rs, rt` | Suma sin signo |
| `dsub` | `dsub rd, rs, rt` | Resta con signo |
| `dsubu` | `dsubu rd, rs, rt` | Resta sin signo |
| `dmul` | `dmul rd, rs, rt` | Multiplicación con signo |
| `dmulu` | `dmulu rd, rs, rt` | Multiplicación sin signo |
| `ddiv` | `ddiv rd, rs, rt` | División con signo |
| `ddivu` | `ddivu rd, rs, rt` | División sin signo |
| `and` | `and rd, rs, rt` | AND lógico |
| `or` | `or rd, rs, rt` | OR lógico |
| `nor` | `nor rd, rs, rt` | NOR lógico |
| `xor` | `xor rd, rs, rt` | XOR lógico |
| `slt` | `slt rd, rs, rt` | Set on less than con signo |
| `sltu` | `sltu rd, rs, rt` | Set on less than sin signo |
| `movz` | `movz rd, rs, rt` | Mueve si `rt` es cero |
| `movn` | `movn rd, rs, rt` | Mueve si `rt` no es cero |

## Punto flotante

| Instrucción | Sintaxis | Descripción |
|---|---|---|
| `add.d` | `add.d fd, fs, ft` | Suma double |
| `sub.d` | `sub.d fd, fs, ft` | Resta double |
| `mul.d` | `mul.d fd, fs, ft` | Multiplicación double |
| `div.d` | `div.d fd, fs, ft` | División double |
| `mov.d` | `mov.d fd, fs` | Copia double |
| `cvt.d.l` | `cvt.d.l fd, fs` | Entero a double |
| `cvt.l.d` | `cvt.l.d fd, fs` | Double a entero |
| `c.lt.d` | `c.lt.d fs, ft` | Compara menor |
| `c.le.d` | `c.le.d fs, ft` | Compara menor o igual |
| `c.eq.d` | `c.eq.d fs, ft` | Compara igual |
| `mtc1` | `mtc1 rt, fs` | Mueve entero a FP |
| `mfc1` | `mfc1 rt, fs` | Mueve FP a entero |

## Control

| Instrucción | Sintaxis | Descripción |
|---|---|---|
| `nop` | `nop` | No hace nada |
| `halt` | `halt` | Finaliza la simulación |
