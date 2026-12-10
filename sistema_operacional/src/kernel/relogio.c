#include "kernel.h"
#include "quadros.h"

/* Entrega caracteres aos processos bloqueados por leitura. Grava o
 * caractere no r0 salvo e torna o leitor PRONTO. */
void trata_pendencias(void)
{
    // Percorre todos os processos.
    for (int i=0; i<MAX_PROCESSOS; i++)
    {
        // Encontra um processo bloqueado por leitura.
        if (tabela_processos[i].estado == BLOQUEADO &&
            tabela_processos[i].motivo_bloqueio == BLOQ_LEITURA)
        {
            // Não há caractere. 
            if (console_disponivel() == 0)
            {
                return;
            }

            // Há caractere. Retorna o caractere e desbloqueia o processo.
            tabela_processos[i].contexto[0] = console_le();
            tabela_processos[i].motivo_bloqueio = BLOQ_NENHUM;
            torna_pronto(i);
        }
    }
}
 
/* Trata o quantum e as operacoes pendentes antes de escolher o proximo. */
int trata_relogio(int *quadro)
{
    registra_interrupcao(10);
    quadros_atualiza_lru();
    salva_contexto(quadro);
    trata_pendencias();

    // Há processo rodando.
    if (processo_atual != -1)
    {
        if (tabela_processos[processo_atual].estado == EXECUTANDO &&
            ESCALONADOR != ESC_SIMPLES)
        {
            quantum_restante--;

            // Caso não haja quantum, remove o processo atual.
            if (quantum_restante == 0)
            {
                registra_preempcao(tabela_processos[processo_atual].registro_metricas);
                atualiza_prioridade(processo_atual);
                torna_pronto(processo_atual);
                processo_atual = -1;
            }
        }
    }

    so_escalona();

    if (processo_atual == -1)
    {
        return 1;
    }

    restaura_contexto(quadro);

    return 0;
}