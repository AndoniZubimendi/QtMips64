.data
nums: .word 1, 6, 3, 4, 7
cant: .word 5

.code
daddi $t0, $0, nums
ld $t1, cant($0)
dadd $t2, $0, $0
loop:   ld $t3, 0($t0)
        andi $t4, $t3, 1
        beqz $t4, es_par
        dadd $t2, $t2, $t3
es_par: daddi $t0, $t0, 8
        daddi $t1, $t1, -1
        bnez $t1, loop
        halt
