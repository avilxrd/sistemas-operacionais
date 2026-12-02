#ifndef SWAP_H
#define SWAP_H

/* Limpa o estado de swap associado a uma vaga de processo. */
void swap_inicializa_processo(int index);

/* Grava a página de dados do processo no setor de swap reservado. */
int swap_salva_dados(int index, int quadro);

/* Restaura a página do swap; retorna 1 se havia cópia, 0 se não havia, -1 em erro. */
int swap_carrega_dados(int index, int quadro);

#endif