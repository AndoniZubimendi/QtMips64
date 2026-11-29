# Directivas

Ver también [Directivas del lenguaje](../programacion/directivas.md).

| Directiva | Ejemplo | Descripción |
|---|---|---|
| `.data` | `.data` | Sección de datos |
| `.text` | `.text` | Sección de código |
| `.code` | `.code` | Alias de `.text` |
| `.word` | `.word 1, 2` | Valores de 64 bits |
| `.word32` | `.word32 0x10000` | Valores de 32 bits |
| `.word16` | `.word16 0xffff` | Valores de 16 bits |
| `.byte` | `.byte 1, 2, 3` | Valores de 8 bits |
| `.double` | `.double 2.5` | Valores `double` |
| `.ascii` | `.ascii "Hola"` | Cadena sin terminador |
| `.asciiz` | `.asciiz "Hola"` | Cadena con terminador |
| `.space` | `.space 64` | Reserva bytes |
| `.align` | `.align 8` | Alinea la posición |
| `.org` | `.org 128` | Fija la posición |
| `.global` | `.global main` | Declara símbolo global |
