#include "metricas.h"
#include "mancha.h"
#include "relatorio.h"

void console_texto(char *texto)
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
    console_texto("\n\n========== Metricas do SO ==========\n");
    // console_texto("Resumo da execucao\n");
    // console_texto("  Processos criados: ");
    // console_inteiro(total_criados);
    // console_texto("\n  Preempcoes: ");
    // console_inteiro(total_preemps);
    console_texto("\n  Tempo total (instrucoes): ");
    tempo_imprime(&tempo_total);
    // console_texto("\n  Tempo ocioso (instrucoes): ");
    // tempo_imprime(&tempo_ocioso);
    console_texto("\n  Substituicoes de paginas: ");
    console_inteiro(consulta_substituicoes());

    console_texto("\n\nInterrupcoes (tipo: quantidade)\n");
    int imprimiu_interrupcao = 0;
    for (int i=0; i<16; i++)
    {
        if(i == 5)
        {
            if (interrupcoes[i] != 0)
            {
                if (imprimiu_interrupcao)
                {
                    console_escreve('\n');
                }
                console_texto("  ");
                console_inteiro(i);
                console_texto(": ");
                console_inteiro(interrupcoes[i]);
                imprimiu_interrupcao = 1;
            }
        }
    }

    // console_texto("\n\nProcessos (tempos em instrucoes)\n");
    // console_texto("Estados: P=pronto, E=executando, B=bloqueado\n");
    for (int i=0; i<total_criados; i++)
    {
        console_texto("\nPID ");
        console_inteiro(historico[i].pid);
        // if (historico[i].estado == LIVRE)
        // {
        //     console_texto(" - encerrado\n  Tempo de retorno: ");
        //     tempo_imprime(&historico[i].retorno);
        // }
        // else
        // {
        //     console_texto(" - ativo\n  Tempo de retorno: pendente");
        // }
        // console_texto("\n  Preempcoes: ");
        // console_inteiro(historico[i].preemps);
        console_texto("\n  Faltas de pagina: ");
        console_inteiro(historico[i].faltas_pagina);

        // console_texto("\n  Entradas nos estados P/E/B: ");
        // console_inteiro(historico[i].entradas[PRONTO]);
        // console_escreve('/');
        // console_inteiro(historico[i].entradas[EXECUTANDO]);
        // console_escreve('/');
        // console_inteiro(historico[i].entradas[BLOQUEADO]);
        // console_texto("\n  Tempos P/E/B: ");
        // tempo_imprime(&historico[i].tempos[PRONTO]);
        // console_escreve('/');
        // tempo_imprime(&historico[i].tempos[EXECUTANDO]);
        // console_escreve('/');
        // tempo_imprime(&historico[i].tempos[BLOQUEADO]);
        // console_texto("\n  Resposta media: ");
        // if (historico[i].respostas == 0)
        // {
        //     console_texto("n/a");
        // }
        // else
        // {
        //     tempo_media(&media, &historico[i].resposta_total, historico[i].respostas);
        //     tempo_imprime(&media);
        // }
        // console_texto("\n  Respostas concluidas: ");
        // console_inteiro(historico[i].respostas);
        // console_escreve('\n');
    }
    // console_texto("\n=====================================\n");
}
