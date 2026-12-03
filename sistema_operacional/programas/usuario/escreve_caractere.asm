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

_f_espera_processo:
        push    bp
        ld      bp, sp
        ld      r1, (bp+4)
        ld      r0, 4
        trap    7

        ld      sp, bp
        pop     bp
        ret

; Encerra o processo indicado em pid. Com pid=0, encerra o chamador.
_f_mata_processo:
        push    bp
        ld      bp, sp
        ld      r1, (bp+4)
        ld      r0, 3
        trap    7
        ld      sp, bp
        pop     bp
        ret

; Salta para o primeiro endereço após as três páginas declaradas.
_f_salta_pagina_ausente:
        jmp     1536

; Salta para uma rotina que fica depois de uma área de 512 bytes.
; A busca da rotina deve causar a carga sob demanda da página 1.
_f_salta_pagina_codigo_dois:
        jmp     _f_codigo_pagina_dois
        .ds     256

; Imprime C para indicar que a execução chegou à segunda página, depois loopa.
_f_codigo_pagina_dois:
        ld      r1, 80  ; ASCII 80 = P
        ld      r0, 1
        trap    7

        ld      r1, 50  ; ASCII 50 = 2
        ld      r0, 1
        trap    7
        
        jmp     _f_codigo_pagina_tres
        .ds     256

; Imprime E e retorna à função C que iniciou o ciclo.
_f_codigo_pagina_tres:
        ld      r1, 80  ; ASCII 80 = P
        ld      r0, 1
        trap    7

        ld      r1, 51  ; ASCII 51 = 3
        ld      r0, 1
        trap    7

        ret

; Salta para a quarta página para que ela entre no conjunto de trabalho.
_f_salta_pagina_codigo_quatro:
        jmp     _f_codigo_pagina_quatro

        .ds     256

; Retorna ao chamador em teste_b, mantendo a página recém-acessada no teste.
_f_codigo_pagina_quatro:
        ret
