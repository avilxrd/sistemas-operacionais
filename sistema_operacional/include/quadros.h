#ifndef QUADROS_H
#define QUADROS_H

/* Inicializa o gerenciador.
 * primeiro_livre é o índice do primeiro quadro disponível para processos. */
void quadros_inicializa(int primeiro_livre);

/* Retorna o índice de um quadro livre ou -1 se não houver. */
int quadro_aloca(void);

/* Devolve um quadro previamente alocado. Retorna 0 ou -1. */
int quadro_libera(int quadro);

#endif
