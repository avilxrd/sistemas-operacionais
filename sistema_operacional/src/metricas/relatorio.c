#include "metricas.h"
#include "mancha.h"
#include "relatorio.h"

void metricas_texto(char *texto)
{
    while (*texto != 0)
    {
        console_escreve(*texto);
        texto++;
    }
}

void tempo_imprime(struct Tempo *tempo)
{
    
    if (tempo->blocos == 0)
    {
        console_inteiro(tempo->unidades);
        return;
    }

    console_inteiro(tempo->blocos);

    if (tempo->unidades < 1000)
    {
        console_escreve('0');
    }

    if (tempo->unidades < 100)
    {
        console_escreve('0');
    }

    if (tempo->unidades < 10)
    {
        console_escreve('0');
    }

    console_inteiro(tempo->unidades);
}

void imprime_metricas(void)
{
    struct Tempo media;

    finaliza_metricas();
    metricas_texto("\nMetricas (tempos em instrucoes):");
    metricas_texto("\nProcessos criados: ");
    console_inteiro(total_criados);
    metricas_texto(" | preempcoes: ");
    console_inteiro(total_preemps);
    metricas_texto("\nTempo total: ");
    tempo_imprime(&tempo_total);
    metricas_texto(" | ocioso: ");
    tempo_imprime(&tempo_ocioso);
    metricas_texto("\nSubstituicoes de paginas: ");
    console_inteiro(consulta_substituicoes());

    metricas_texto("\nInterrupcoes [tipo:quantidade]:");
    for (int i=0; i<16; i++)
    {
        if (i == 8)
        {
            metricas_texto("\n");
        }
        console_escreve(' ');
        console_inteiro(i);
        console_escreve(':');
        console_inteiro(interrupcoes[i]);
    }

    metricas_texto("\nPor processo (P=pronto E=executando B=bloqueado):\n");
    for (int i=0; i<total_criados; i++)
    {
        metricas_texto("PID ");
        console_inteiro(historico[i].pid);
        if (historico[i].estado == LIVRE)
        {
            metricas_texto(" encerrado | retorno: ");
            tempo_imprime(&historico[i].retorno);
        }
        else
        {
            metricas_texto(" ativo | retorno: pendente");
        }
        metricas_texto(" | preempcoes: ");
        console_inteiro(historico[i].preemps);
        metricas_texto(" | faltas de pagina: ");
        console_inteiro(historico[i].faltas_pagina);
        
        metricas_texto("\n  Entradas P/E/B: ");
        console_inteiro(historico[i].entradas[PRONTO]);
        console_escreve('/');
        console_inteiro(historico[i].entradas[EXECUTANDO]);
        console_escreve('/');
        console_inteiro(historico[i].entradas[BLOQUEADO]);
        metricas_texto(" | tempos P/E/B: ");
        tempo_imprime(&historico[i].tempos[PRONTO]);
        console_escreve('/');
        tempo_imprime(&historico[i].tempos[EXECUTANDO]);
        console_escreve('/');
        tempo_imprime(&historico[i].tempos[BLOQUEADO]);
        metricas_texto("\n  Resposta media: ");
        if (historico[i].respostas == 0)
        {
            metricas_texto("n/a");
        }
        else
        {
            tempo_media(&media, &historico[i].resposta_total, historico[i].respostas);
            tempo_imprime(&media);
        }
        metricas_texto(" | respostas concluidas: ");
        console_inteiro(historico[i].respostas);
        console_escreve(10);
    }
}
