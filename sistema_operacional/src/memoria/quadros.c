#include "quadros.h"
#include "processo.h"

#define TOTAL_QUADROS    2048
#define BITS_POR_PALAVRA 16
#define PALAVRAS_BITMAP  128

#define QUADROS_COM_METADADOS 128
#define QUADRO_INICIO_LIVRE 64
#define QUADRO_LIMITE_BAIXO 128
#define QUADRO_INICIO_PILHAS 104

#define MAX_QUADROS_PAGINAVEIS 40

int quadros_bitmap[PALAVRAS_BITMAP];
int quadros_primeiro_livre;
int quadros_cursor;

int quadro_dono_processo[QUADROS_COM_METADADOS];
int quadro_indice_pte[QUADROS_COM_METADADOS];

int quadro_fila_fifo[MAX_QUADROS_PAGINAVEIS];
int quadro_fila_fifo_quantidade;

int quadros_ocupado(int quadro)
{
    int palavra = quadro / BITS_POR_PALAVRA;
    int bit     = quadro % BITS_POR_PALAVRA;
    int mascara = 1 << bit;

    return (quadros_bitmap[palavra] & mascara) != 0;
}

void quadros_marca(int quadro)
{
    int palavra = quadro / BITS_POR_PALAVRA;
    int bit     = quadro % BITS_POR_PALAVRA;
    int mascara = 1 << bit;

    quadros_bitmap[palavra] = quadros_bitmap[palavra] | mascara;
}

void quadros_desmarca(int quadro)
{
    int palavra = quadro / BITS_POR_PALAVRA;
    int bit     = quadro % BITS_POR_PALAVRA;
    int mascara = 1 << bit;

    quadros_bitmap[palavra] = quadros_bitmap[palavra] & ~mascara;
}

void quadros_inicializa(int primeiro_livre)
{
    quadro_fila_fifo_quantidade = 0;

    for (int i=0; i<PALAVRAS_BITMAP; i++)
    {
        quadros_bitmap[i] = 0;
    }

    for (int i=0; i<QUADROS_COM_METADADOS; i++)
    {
        quadro_dono_processo[i] = -1;
        quadro_indice_pte[i]    = -1;
    }

    if (primeiro_livre < QUADRO_INICIO_LIVRE)
    {
        primeiro_livre = QUADRO_INICIO_LIVRE;
    }

    if (primeiro_livre > QUADRO_INICIO_PILHAS)
    {
        primeiro_livre = QUADRO_INICIO_PILHAS;
    }

    quadros_primeiro_livre = primeiro_livre;
    quadros_cursor = primeiro_livre;

    /* Reserva a região da BIOS, do vetor e do Kernel. */
    for (int i=0; i<primeiro_livre; i++)
    {
        quadros_marca(i);
    }

    /* Reserva as pilhas fixas da BIOS e do Kernel. */
    for (int i=QUADRO_INICIO_PILHAS; i<QUADRO_LIMITE_BAIXO; i++)
    {
        quadros_marca(i);
    }

    /* Ignora os quadros altos (primeira versao). */
    for (int i=QUADRO_LIMITE_BAIXO; i<TOTAL_QUADROS; i++)
    {
        quadros_marca(i);
    }
}

int quadro_aloca(void)
{
    int inicio, fim;

    for (int passagem=0; passagem<2; passagem++)
    {
        if (passagem == 0)
        {
            inicio = quadros_cursor;
            fim = QUADRO_INICIO_PILHAS;
        }
        else
        {
            inicio = quadros_primeiro_livre;
            fim = quadros_cursor;
        }
        
        for (int quadro=inicio; quadro<fim; quadro++)
        {
            if (!quadros_ocupado(quadro))
            {
                quadros_marca(quadro);
                quadro_dono_processo[quadro] = -1;
                quadro_indice_pte[quadro] = -1;

                if (quadro+1 >= QUADRO_INICIO_PILHAS)
                {
                    quadros_cursor = quadros_primeiro_livre;
                }
                else
                {
                    quadros_cursor = quadro+1;
                }
                
                return quadro;
            }
        }
    }
    return -1;
}

int quadro_libera(int quadro)
{
    int posicao;

    if (quadro < quadros_primeiro_livre || quadro >= QUADRO_INICIO_PILHAS)
    {
        return -1;
    }

    if (!quadros_ocupado(quadro))
    {
        return -1;
    }

    if (quadro_dono_processo[quadro] != -1)
    {
        for (posicao=0; posicao<quadro_fila_fifo_quantidade; posicao++)
        {
            if (quadro_fila_fifo[posicao] == quadro)
            {
                break;
            }
        }

        for (int i=posicao; i<quadro_fila_fifo_quantidade-1; i++)
        {
            quadro_fila_fifo[i] = quadro_fila_fifo[i+1];
        }

        if (posicao < quadro_fila_fifo_quantidade)
        {
            quadro_fila_fifo_quantidade--;
        }
    }

    quadros_desmarca(quadro);

    quadro_dono_processo[quadro] = -1;
    quadro_indice_pte[quadro] = -1;

    if (quadro < quadros_cursor)
    {
        quadros_cursor = quadro;
    }

    return 0;
}

int quadro_registra_pagina(int quadro, int processo, int pte)
{
    if (quadro   < 0 || quadro   >= QUADROS_COM_METADADOS || 
        processo < 0 || processo >= MAX_PROCESSOS || 
        pte      < 0 || pte      >= 256           || !quadros_ocupado(quadro))
    {
        return -1;
    }

    if (quadro_dono_processo[quadro] != -1 || quadro_fila_fifo_quantidade >= MAX_QUADROS_PAGINAVEIS)
    {
        return -1;
    }
    quadro_fila_fifo[quadro_fila_fifo_quantidade] = quadro;
    quadro_fila_fifo_quantidade++;

    quadro_dono_processo[quadro] = processo;
    quadro_indice_pte[quadro] = pte;
    return 0;
}

int quadro_processo(int quadro)
{
    if (quadro < 0 || quadro >= QUADROS_COM_METADADOS)
    {
        return -1;
    }

    return quadro_dono_processo[quadro];
}

int quadro_pte(int quadro)
{
    if (quadro < 0 || quadro >= QUADROS_COM_METADADOS)
    {
        return -1;
    }

    return quadro_indice_pte[quadro];
}

/* Escolhe o quadro registrado a há mais tempo. */
int quadro_escolhe_fifo(void)
{
    if (quadro_fila_fifo_quantidade == 0)
    {
        return -1;
    }

    return quadro_fila_fifo[0];
}