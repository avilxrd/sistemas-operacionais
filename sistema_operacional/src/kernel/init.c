#include "kernel.h"
#include "quadros.h"
#include "programa.h"
#include "processo.h"

/*  Primeiro quadro livre que entregamos para o processo. (64 - 103) */
#define PRIMEIRO_QUADRO_LIVRE 91

int pid_init;
 
int kernel_pid_init(void)
{
    return pid_init;
}

/* Inicializa a tabela e cria o init. Retorna o endereco do contexto inicial,
 * ou -1 se nao puder iniciar. */
int kernel_inicio(void)
{
    processo_atual   = -1;
    proximo_pid      =  1;
    quant_prontos    =  0;
    quantum_restante =  0;

    int index_init;

    for (int i=0; i<MAX_PROCESSOS; i++)
    {
        tabela_processos[i].pid    = 0;
        tabela_processos[i].estado = LIVRE;
    }

    quadros_inicializa(PRIMEIRO_QUADRO_LIVRE);

    inicializa_metricas();

    // index_init = cria_processo((int)init);
    index_init = cria_processo_programa(TESTE_A);

    if (index_init == -1)
    {
        return -1;
    }

    pid_init = tabela_processos[index_init].pid;

    if (cria_processo_programa(TESTE_B) == -1)
    {
        return -1;
    }

    if (cria_processo_programa(TESTE_C) == -1)
    {
        return -1;
    }

    if (cria_processo_programa(TESTE_D) == -1)
    {
        return -1;
    }

    if (cria_processo_programa(TESTE_SEGFAULT) == -1)
    {
        return -1;
    }

    if (cria_processo_programa(TESTE_EXCECAO_1) == -1)
    {
        return -1;
    }

    so_escalona();

    if (processo_atual == -1)
    {
        return -1;
    }

    return (int) &tabela_processos[processo_atual].contexto[0];
}
