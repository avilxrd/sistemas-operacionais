/* Teste simples de execução: imprime uma sequência e encerra o processo. */
void escreve_caractere(int c);
void mata_processo(int pid);

void teste_d(void)
{
    for (int i = 0; i < 5; i++)
    {
        escreve_caractere('D');
        escreve_caractere('0' + i);
        escreve_caractere(' ');
    }

    escreve_caractere('\n');
    mata_processo(0);

    /* O processo não deve continuar depois de solicitar sua própria morte. */
    for (;;)
    {
    }
}
