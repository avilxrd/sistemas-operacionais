/* Programa mínimo de referência para validar carga a partir do endereço 0. */
void escreve_caractere(int c);

void teste_a(void)
{
    int contador = 0;

    for (;;)
    {
        escreve_caractere('0' + contador);
        contador++;

        if (contador == 10)
        {
            contador = 0;
        }
    }
}
