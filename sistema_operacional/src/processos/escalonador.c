#include "escalonador.h"

/* Round-Robin */
int fila_prontos[MAX_PROCESSOS]; // Guarda o index, nao o PID
int quantum_restante;
int quant_prontos;

void remove_fila(int index)
{
    for (int i=0; i<quant_prontos; i++)
    {
        if (fila_prontos[i] == index)
        {
            for (int j=i; j<quant_prontos-1; j++)
            {
                fila_prontos[j] = fila_prontos[j+1];
            }
        
            quant_prontos--;
            return;
        }
    }
}

void atualiza_prioridade(int index)
{
    int tempo_usado;
    int fracao;

    tempo_usado = QUANTUM - quantum_restante;
    fracao = (tempo_usado * 1000) / QUANTUM;

    tabela_processos[index].prioridade = (tabela_processos[index].prioridade + fracao)/2;
}

/* Continuar o atual enquanto ele puder executar. */
void so_escalona(void)
{
    int escolhido;

    if (processo_atual != -1)
    {
        if (tabela_processos[processo_atual].estado == EXECUTANDO)
        {
            return;
        }

        if (tabela_processos[processo_atual].estado == BLOQUEADO)
        {
            atualiza_prioridade(processo_atual);
        }
    }

    processo_atual = -1;

    if (quant_prontos == 0)
    {
        registra_ociosidade(1);
        return;
    }

    escolhido = fila_prontos[0];

    if (ESCALONADOR == ESC_PRIORIDADE)
    {
        for (int i=1; i<quant_prontos; i++)
        {
            if (tabela_processos[fila_prontos[i]].prioridade < 
                tabela_processos[escolhido].prioridade)
            {
                escolhido = fila_prontos[i];
            }
        }
    }

    if (ESCALONADOR == ESC_SIMPLES)
    {
        for (int i=0; i<MAX_PROCESSOS; i++)
        {
            if (tabela_processos[i].estado == PRONTO)
            {
                escolhido = i;
                break;
            }
        }
    }

    registra_ociosidade(0);
    processo_atual = escolhido;
    remove_fila(processo_atual);

    muda_estado(processo_atual, EXECUTANDO);
    quantum_restante = QUANTUM;


    // Imprime $[n] sempre que o escalonador escolher um processo para executar.
    console_escreve('\n');
    console_escreve('$');
    console_escreve('[');
    console_escreve('0' + processo_atual);
    console_escreve(']');
    console_escreve('\n');
}

int adiciona_fila(int index)
{
    if (index < 0 || index >= MAX_PROCESSOS)
    {
        return -1;
    }

    for (int i = 0; i < quant_prontos; i++)
    {
        if (fila_prontos[i] == index)
        {
            return 0;
        }
    }

    if (quant_prontos >= MAX_PROCESSOS)
    {
        return -1;
    }

    fila_prontos[quant_prontos] = index;
    quant_prontos++;

    return 1;
}