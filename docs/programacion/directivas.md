# Directivas

| Directiva | Descripción |
|---|---|
| `.data` | Cambia a la sección de datos. |
| `.text` | Cambia a la sección de código. |
| `.code` | Alias de `.text` en el simulador. |
| `.word` | Reserva 8 bytes por valor. |
| `.word32` | Reserva 4 bytes por valor. |
| `.word16` | Reserva 2 bytes por valor. |
| `.byte` | Reserva 1 byte por valor. |
| `.double` | Reserva 8 bytes para un `double`. |
| `.ascii` | Escribe una cadena sin terminador. |
| `.asciiz` | Escribe una cadena con terminador nulo. |
| `.space` | Reserva N bytes. |
| `.align` | Alinea la posición actual. |
| `.org` | Fija la posición actual. |
| `.global` | Declara un símbolo global y verifica que exista. |

## Ejemplos

```asm
.data
msg:    .asciiz "Hola"
numero: .word 42
tabla:  .word32 0x10000, 0x10008
dato:   .double 2.5
buffer: .space 64
```

## `.global`

`.global main` declara que `main` es global. En QtMips64 todos los símbolos son
visibles dentro del archivo; la directiva verifica que el símbolo exista y no
cambia de sección.
