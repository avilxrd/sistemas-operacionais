/* Segundo módulo de referência; cada imagem ocupa seu próprio setor. */
void escreve_caractere(int c);

void teste_b(void)
{
    escreve_caractere('B');
    for (;;) {}
}
