#include "kernel.h"

/* Conta uma excecao e encerra o processo que a provocou. */
int trata_excecao(int *quadro, int numero)
{
    registra_interrupcao(numero);
    
    if ((quadro[CTX_SR] & 32768) != 0 || processo_atual == -1)
    {
        imprime_metricas();
        return -1;
    }

    salva_contexto(quadro);
    if (tabela_processos[processo_atual].pid == kernel_pid_init())
    {
        mata_processo(0);
        imprime_metricas();
        return -1;
    }

    mata_processo(0);
    so_escalona();
    if (processo_atual == -1)
    {
        return 1;
    }
    restaura_contexto(quadro);
    return 0;
}
