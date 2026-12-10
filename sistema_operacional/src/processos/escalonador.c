#include "escalonador.h"

/* Fila contendo os processos que estão prontos para serem executados. 
 * Guarda o índice dos processos, e não o PID. */
int fila_prontos[MAX_PROCESSOS]; 

int quantum_restante;
int quant_prontos;

int adiciona_fila(int index)
{
    // Rejeita índices fora da tabela de processos.
    if (index<0 || index >= MAX_PROCESSOS)
    {
        return -1;
    }

    // Evita inserir o mesmo processo mais de uma vez.
    for (int i=0; i<quant_prontos; i++)
    {
        // Já estava na fila.
        if (fila_prontos[i] == index)
        {
            return 0;
        }
    }

    // Nao deixa passar a capacidade da fila.
    if (quant_prontos >= MAX_PROCESSOS)
    {
        return -1;
    }

    // Processo vai para o final da fila de prontos.
    fila_prontos[quant_prontos] = index;
    quant_prontos++;

    return 1; // Sucesso.
}
    
void remove_fila(int index)
{
    // Percorre os processos prontos procurando um processo.
    for (int i=0; i<quant_prontos; i++)
    {
        // Encontrou.
        if (fila_prontos[i] == index)
        {
            // Desloca os outros processos uma casa à esquerda (a partir do processo encontrado).
            for (int j=i; j<quant_prontos-1; j++)
            {
                fila_prontos[j] = fila_prontos[j+1];
            }
            
            // Decrementa a quantidade de prontos.
            quant_prontos--;
            return;
        }
    }
}

void atualiza_prioridade(int index)
{
    int tempo_usado;
    int fracao;

    // Quantidade de "ticks" de quantum utilizado.
    tempo_usado = QUANTUM - quantum_restante;
    // Fração utilizada de quantum numa escala de 0-1000.
    fracao = (tempo_usado * 1000) / QUANTUM;

    // Média entre a prioridade anterior e o uso atual. Quanto menor o valor, maior a prioridade.
    tabela_processos[index].prioridade = (tabela_processos[index].prioridade + fracao)/2;
}

//  Escalonador de Processos. 3 políticas implementadas.
//  Round-Robin, Prioridade e Simples.
void so_escalona(void)
{
    int escolhido;

    // Há um processo.
    if (processo_atual != -1)
    {
        // Caso possa, continua executando.
        if (tabela_processos[processo_atual].estado == EXECUTANDO)
        {
            return;
        }

        // Foi bloqueado. Atualiza a prioridade.
        if (tabela_processos[processo_atual].estado == BLOQUEADO)
        {
            atualiza_prioridade(processo_atual);
        }
    }

    // O processo será trocado. O escalonador escolherá o próximo com base na política.
    processo_atual = -1;

    // Não há processos prontos.
    if (quant_prontos == 0)
    {
        registra_ociosidade(1);
        return;
    }

    // Round-Robin: escolhe o primeiro processo pronto.
    escolhido = fila_prontos[0];

    // Prioridade: entre os processos da fila, escolhe o que tem o menor valor de prioridade.
    if (ESCALONADOR == ESC_PRIORIDADE)
    {
        // Percorre os processos prontos.
        for (int i=1; i<quant_prontos; i++)
        {
            // Prioridade do processo [i] < prioridade do processo atual, troca o processo escolhido.
            if (tabela_processos[fila_prontos[i]].prioridade < 
                tabela_processos[escolhido].prioridade)
            {
                escolhido = fila_prontos[i];
            }
        }
    }

    // Simples: ignora a fila e escolhe o primeiro PRONTO no vetor de processos.
    if (ESCALONADOR == ESC_SIMPLES)
    {
        // Percorre todos os processos.
        for (int i=0; i<MAX_PROCESSOS; i++)
        {
            // Encontrou um pronto.
            if (tabela_processos[i].estado == PRONTO)
            {
                escolhido = i;
                break;
            }
        }
    }

    // Agora há um processo ativo. Para a ociosidade.
    registra_ociosidade(0);

    // Define o escolhido como atual e remove da fila.
    processo_atual = escolhido;
    remove_fila(processo_atual);

    // Registra a mudança de estado e restaura o quantum.
    muda_estado(processo_atual, EXECUTANDO);
    quantum_restante = QUANTUM;

    // Print pra acompanhar a troca de processos pelo escalonador no console.
    console_escreve('\n');
    console_escreve('$');
    console_escreve('[');
    console_escreve('0' + processo_atual);
    console_escreve(']');
    console_escreve('\n');
}
