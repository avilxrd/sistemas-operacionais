void escreve_caractere(int c);
void salta_pagina_codigo_dois(void);
void salta_pagina_ausente(void);

/* Imprime B e permanece ativo enquanto o kernel executa os demais processos. */
void teste_b(void)
{
    escreve_caractere('\n');
    escreve_caractere('B');
    escreve_caractere('\n');

    salta_pagina_codigo_dois();

    for (;;) {}
}