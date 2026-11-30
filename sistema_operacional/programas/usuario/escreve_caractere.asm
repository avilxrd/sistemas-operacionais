; Ponte C para a syscall SO_ESCREVE. Montada junto de cada programa
; porque os módulos de usuário são montados isoladamente, sem ligador.
_f_escreve_caractere:
        push    bp
        ld      bp, sp
        ld      r1, (bp+4)
        ld      r0, 1
        trap    7
        ld      sp, bp
        pop     bp
        ret
