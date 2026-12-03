void escreve_caractere(int c);
void salta_pagina_codigo_dois(void);
void salta_pagina_codigo_quatro(void);
void salta_pagina_ausente(void);
void mata_processo(int pid);

/* Percorre repetidamente quatro páginas de código para testar substituição. */
void teste_b(void)
{
    int repeticao;

    for (repeticao = 0; repeticao < 8; repeticao++)
    {
        escreve_caractere('B');
        escreve_caractere('1' + repeticao);
        escreve_caractere(' ');
        salta_pagina_codigo_dois();
        salta_pagina_codigo_quatro();
    }

    escreve_caractere('!');
    escreve_caractere('\n');
    mata_processo(0);

    /* Protege contra uma falha inesperada no encerramento. */
    for (;;)
    {
    }
}
