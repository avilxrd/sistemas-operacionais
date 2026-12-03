#ifndef QUADROS_H
#define QUADROS_H

/* Inicializa o gerenciador.
 * primeiro_livre é o índice do primeiro quadro disponível para processos. */
void quadros_inicializa(int primeiro_livre);

/* Retorna o índice de um quadro livre ou -1 se não houver. */
int quadro_aloca(void);

/* Devolve um quadro previamente alocado. Retorna 0 ou -1. */
int quadro_libera(int quadro);

/* Registra a página virtual dona do quadro. Retorna 0 ou -1. */
int quadro_registra_pagina(int quadro, int processo, int pte);

/* Consulta o processo dono; retorna -1 se o quadro não tiver uma página registrada. */
int quadro_processo(int quadro);

/* Consulta o índice PTE associado; retorna -1 se não houver registro. */
int quadro_pte(int quadro);

/* Retorna o quadro paginável mais antigo, ou -1 se nao houver candidato. */
int quadro_escolhe_fifo(void);


#endif
