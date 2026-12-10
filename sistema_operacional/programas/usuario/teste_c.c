/* Teste simples: escreve uma linha identificável e encerra o processo. */
void escreve_caractere(int c);
void mata_processo(int pid);

void teste_c(void)
{
    escreve_caractere('T');
    escreve_caractere('E');
    escreve_caractere('S');
    escreve_caractere('T');
    escreve_caractere('E');
    escreve_caractere('_');
    escreve_caractere('C');
    escreve_caractere('\n');

    mata_processo(0);

    /* O processo não deve continuar depois de solicitar sua própria morte. */
    for (;;)
    {
    }
}
