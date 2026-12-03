/* Programa mínimo de referência para validar carga a partir do endereço 0. */
void escreve_caractere(int c);
void mata_processo(int pid);
void espera_processo(int pid);

/* Escreve 50 dígitos em grupos de dez e encerra para produzir um relatório finito. */
void teste_a(void)
{
    int contador;
    int repeticao;

    contador = 0;

    for (repeticao = 0; repeticao < 50; repeticao++)
    {
        escreve_caractere('A');
        escreve_caractere('0' + contador);
        escreve_caractere(' ');
        contador++;

        if (contador == 10)
        {
            contador = 0;
        }
    }

    espera_processo(2);
    
    escreve_caractere('!');
    escreve_caractere('\n');
    mata_processo(0);

    /* Protege contra uma falha inesperada no encerramento. */
    for (;;)
    {
    }
}
