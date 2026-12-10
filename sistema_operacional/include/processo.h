#ifndef PROCESSO_H
#define PROCESSO_H

/* Limite de processos simultaneos. Uma entrada LIVRE pode ser reutilizada. */
#define MAX_PROCESSOS 8

/* Quantum entre 1 e 32. */
#ifndef QUANTUM
#define QUANTUM 3
#endif

/* Instrucoes por interrupcao. */
#define PERIODO_RELOGIO 16000

/* Tamanho de cada pilha em palavras (16 bits).*/
#define TAMANHO_PILHA 128

/* Indices no quadro de 16 palavras restaurado por rete. */
#define CTX_SP 6 
#define CTX_IP 7 
#define CTX_SR 8 
#define CTX_PT 12 // Posição de s4 no quadro de contexto.

#define MAX_PAGINAS_CODIGO 128

/* Estados possiveis do processo. */
#define LIVRE      0 
#define PRONTO     1
#define EXECUTANDO 2
#define BLOQUEADO  3

/* Motivos possiveis para o bloqueio do processo. */
#define BLOQ_NENHUM   0
#define BLOQ_PROCESSO 1
#define BLOQ_LEITURA  2

#ifndef ESCALONADOR
#define ESCALONADOR ESC_PRIORIDADE
#endif

struct Processo
{
    int pid;                                // Id do processo.             
    int estado;                             // Estado do processo.          
    int contexto[16];                       // Copia dos registradores do processo.    
    
    int pid_esperado;                       // PID alvo quando BLOQ_PROCESSO.    
    int motivo_bloqueio;                    // Motivo pelo qual o processo foi bloqueado.
    int prioridade;                         // 0 - 1000.
    
    int registro_metricas;                  // Indice permanente no historico.
    
    int programa_id;                        // ID no catálogo.
    int paginas_codigo;                     // Quantidade de páginas de código.
    int tabela_paginas;                     // Endereço físico da tabela de páginas.
    int quadro_tabela;                      // Quadro que armazena a tabela.
    int quadro_dados;                       // Quadro fixo de dados e pilha.
};

/* Prepara contexto e pilha e marca PRONTO. Recebe o endereco inicial.
 * Retorna o index na tabela ou -1 se nao houver vaga. Nao entrega a CPU.
 * Rejeita endereco zero; os demais devem apontar para uma funcao de usuario. */
// int cria_processo(int endereco_inicio);

/* Libera quadros e limpa as entradas paginadas do processo. */
void libera_recursos_paginados(int index);

/* Cria um processo paginado a partir do ID do catálogo. 
 * Retorna o índice na tabela ou -1 se falhar. */
int cria_processo_programa(int programa_id);

/* Carrega uma página de código ausente. Retorna 0 em sucesso ou -1 em erro. */
int carrega_pagina_codigo(int index, int pagina);

/* Restaura a página de dados ausente do swap ou a inicializa com zeros. */
int carrega_pagina_dados(int index);

/* Libera a entrada do PID e torna PRONTOS os processos que esperavam por ele.
 * PID 0 significa o proprio processo atual. Retorna 0 para sucesso e -1 para erro.
 * A escolha do proximo processo fica com o chamador. Nao altera processo_atual. */
int mata_processo(int pid);

/* Bloqueia o atual ate a morte do PID informado. Retorna 0 ao registrar
 * a espera, -1 sem processo atual, PID inexistente ou espera por si mesmo.
 * O retorno imediato ao kernel. Usuario so continua depois de ser escalonado.
 * Ciclos ainda nao sao detectados. */
int espera_processo(int pid);

/* Copia 16 palavras do quadro da interrupcao para o processo atual.
 * Nao faz nada se processo_atual == -1. Quadro deve apontar para 16 palavras validas. */
void salva_contexto(int *quadro);

/* Copia o contexto do processo para o quadro da interrupcao.
 * Nao faz nada sem processo atual. */
void restaura_contexto(int *quadro);

/* Modifica o estado de um processo. */
void muda_estado(int index, int novo_estado);

/* Torna um processo pronto e adiciona ele à fila de prontos. 
 * Verifica se ele já está na fila para evitar duplicados.
 * O index que e inserido na fila, nao o PID. */
void torna_pronto(int index);

#endif
