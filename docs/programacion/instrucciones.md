# Instrucciones

QtMips64 soporta instrucciones enteras, de salto, de memoria y de punto
flotante.

## Grupos principales

- Carga y almacenamiento: `lb`, `lbu`, `lh`, `lhu`, `lw`, `lwu`, `ld`, `sb`,
  `sh`, `sw`, `sd`, `l.d`, `s.d`.
- Aritmética inmediata: `daddi`, `daddui`, `andi`, `ori`, `xori`, `lui`,
  `slti`, `sltiu`.
- Aritmética registro-registro: `dadd`, `daddu`, `dsub`, `dsubu`, `and`, `or`,
  `nor`, `xor`, `slt`, `sltu`, `dmul`, `dmulu`, `ddiv`, `ddivu`.
- Saltos y branches: `j`, `jal`, `jr`, `jalr`, `beq`, `bne`, `beqz`, `bnez`,
  `bc1f`, `bc1t`.
- Desplazamientos: `dsll`, `dsrl`, `dsra`, `dsllv`, `dsrlv`, `dsrav`.
- Punto flotante: `add.d`, `sub.d`, `mul.d`, `div.d`, `mov.d`, `cvt.d.l`,
  `cvt.l.d`, `c.lt.d`, `c.le.d`, `c.eq.d`, `mtc1`, `mfc1`.
- Control: `nop`, `halt`.

La sintaxis completa y los efectos de cada instrucción están en
[Referencia de instrucciones](../referencia/instrucciones.md).
