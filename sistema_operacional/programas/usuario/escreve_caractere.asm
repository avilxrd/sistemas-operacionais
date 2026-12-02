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
        
; Salta para a página virtual de código 1, ausente neste programa.
; A busca da próxima instrução deve gerar interrupção 5.
_f_salta_pagina_ausente:
        jmp     1024

; Salta para uma rotina que fica depois de uma área de 512 bytes.
; A busca da rotina deve causar a carga sob demanda da página 1.
_f_salta_pagina_codigo_dois:
        jmp     _f_codigo_pagina_dois

        .ds     256

; Imprime C para indicar que a execução chegou à segunda página, depois loopa.
_f_codigo_pagina_dois:
        ld      r1, 67
        ld      r0, 1
        trap    7
        
        ld      r0, 512
        ld      r1, (r0)        ; Acesso à página de dados ausente.
        ld      r1, 68
        ld      r0, 1
        trap    7               ; Imprime D se a falta não encerrou B.
        jmp     _f_codigo_pagina_dois