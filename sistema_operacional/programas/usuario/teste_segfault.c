/* Provoca acesso a uma página de dados não mapeada para testar o encerramento. */
void escreve_caractere(int c);

void teste_segfault(void)
{
    int *endereco_invalido;

    escreve_caractere('S');
    escreve_caractere('F');
    escreve_caractere('\n');

    /* A página virtual de dados 1 (endereço 512) não é criada pelo sistema. */
    endereco_invalido = (int *) 512;
    *endereco_invalido = 1234;

    /* Não deve chegar aqui: o kernel encerra o processo após a falta inválida. */
    for (;;)
    {
    }
}
