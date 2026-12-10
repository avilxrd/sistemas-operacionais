/* Tenta escrever em uma página presente, mas mapeada como somente leitura. */
void escreve_caractere(int c);

void teste_excecao_1(void)
{
    int *pagina_somente_leitura;

    escreve_caractere('E');
    escreve_caractere('1');
    escreve_caractere('\n');

    /* O kernel mapeia a página virtual 1 como somente leitura para este teste. */
    pagina_somente_leitura = (int *) 512;
    *pagina_somente_leitura = 1234;

    /* Não deve chegar aqui: a escrita provoca a exceção 1 e encerra o processo. */
    for (;;)
    {
    }
}
