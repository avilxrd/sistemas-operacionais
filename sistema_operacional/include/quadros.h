#ifndef QUADROS_H
#define QUADROS_H

#define PAGINACAO_FIFO 0
#define PAGINACAO_LRU 1

#ifndef ALGORITMO_PAGINACAO
#define ALGORITMO_PAGINACAO PAGINACAO_FIFO
#endif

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

/* Atualiza as idades LRU e limpa os bits de acesso das páginas residentes. */
void quadros_atualiza_lru(void);

/* Escolhe a página residente com menor idade LRU. */
int quadro_escolhe_lru(void);

/* Escolhe uma vítima usando a política configurada. */
int quadro_escolhe_vitima(void);

#endif
