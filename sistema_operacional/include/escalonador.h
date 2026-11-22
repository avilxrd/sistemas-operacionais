#ifndef ESCALONADOR_H
#define ESCALONADOR_H

/* Escalonador */
#define ESC_RR         0
#define ESC_PRIORIDADE 1
#define ESC_SIMPLES    2

/* Remove do um processo da fila de prontos.
 * Procura pelo index na fila. Desloca os elementos apos remocao.
 * Decrementa a quantidade de elementos da fila. */
void remove_fila(int index);

/* Mantem o atual enquanto executavel. Escolhe pela politica configurada
 * quando houver bloqueio, morte ou fim do quantum. Nao copia contextos. */
void so_escalona(void);

/* Atualiza a prioridade de um processo. Recebe o
 * index do processo na tabela de processos. */
void atualiza_prioridade(int index);

/* adiciona_fila(); */
int adiciona_fila(int index);

#endif