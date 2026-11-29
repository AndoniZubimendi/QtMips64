# Punto flotante

## Carga y almacenamiento

```asm
.data
valor: .double 2.5

.text
    l.d f2, valor(r0)
    s.d f2, resultado(r0)
```

## Operaciones

```asm
add.d f4, f2, f3
sub.d f4, f2, f3
mul.d f4, f2, f3
div.d f4, f2, f3
mov.d f4, f2
```

## Conversiones

```asm
cvt.d.l f4, f2    ; entero -> double
cvt.l.d f2, f4    ; double -> entero
```

## Comparaciones

```asm
c.lt.d f2, f3
c.le.d f2, f3
c.eq.d f2, f3
bc1t etiqueta
bc1f etiqueta
```

## Mover entre registros enteros y flotantes

```asm
mtc1 r1, f2
mfc1 r1, f2
```

## Ejemplo: DAXPY

```asm
; y[i] = a * x[i] + y[i]
.data
a: .double 2.0
x: .double 1, 2, 3, 4
y: .double 5, 6, 7, 8
```
