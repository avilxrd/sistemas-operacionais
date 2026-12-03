#include "quadros.h"
#include "processo.h"

#define BITS_POR_PALAVRA 16
#define PALAVRAS_BITMAP  7

#define QUADROS_COM_METADADOS 40
#define QUADRO_INICIO_LIVRE 64
#define QUADRO_INICIO_PILHAS 104

#define MAX_QUADROS_PAGINAVEIS 40

int quadro_idade_lru[QUADROS_COM_METADADOS];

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
        quadro_idade_lru[i]     = 0;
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

    /* O bitmap cobre até o fim da região disponível, no quadro 103. */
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
                quadro_dono_processo[quadro - QUADRO_INICIO_LIVRE] = -1;
                quadro_indice_pte[quadro - QUADRO_INICIO_LIVRE] = -1;
                quadro_idade_lru[quadro - QUADRO_INICIO_LIVRE] = 0;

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

    if (quadro_dono_processo[quadro - QUADRO_INICIO_LIVRE] != -1)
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

    quadro_dono_processo[quadro - QUADRO_INICIO_LIVRE] = -1;
    quadro_indice_pte[quadro - QUADRO_INICIO_LIVRE] = -1;
    quadro_idade_lru[quadro - QUADRO_INICIO_LIVRE] = 0;

    if (quadro < quadros_cursor)
    {
        quadros_cursor = quadro;
    }

    return 0;
}

int quadro_registra_pagina(int quadro, int processo, int pte)
{
    int indice;

    if (quadro   < QUADRO_INICIO_LIVRE || quadro >= QUADRO_INICIO_PILHAS ||
        processo < 0 || processo >= MAX_PROCESSOS || 
        pte      < 0 || pte      >= 256           || !quadros_ocupado(quadro))
    {
        return -1;
    }

    indice = quadro - QUADRO_INICIO_LIVRE;

    if (quadro_dono_processo[indice] != -1 || quadro_fila_fifo_quantidade >= MAX_QUADROS_PAGINAVEIS)
    {
        return -1;
    }
    quadro_fila_fifo[quadro_fila_fifo_quantidade] = quadro;
    quadro_fila_fifo_quantidade++;

    quadro_dono_processo[indice] = processo;
    quadro_indice_pte[indice] = pte;
    quadro_idade_lru[indice] = 0;
    return 0;
}

int quadro_processo(int quadro)
{
    if (quadro < QUADRO_INICIO_LIVRE || quadro >= QUADRO_INICIO_PILHAS)
    {
        return -1;
    }

    return quadro_dono_processo[quadro - QUADRO_INICIO_LIVRE];
}

int quadro_pte(int quadro)
{
    if (quadro < QUADRO_INICIO_LIVRE || quadro >= QUADRO_INICIO_PILHAS)
    {
        return -1;
    }

    return quadro_indice_pte[quadro - QUADRO_INICIO_LIVRE];
}

/* Escolhe o quadro registrado a há mais tempo. */
int quadro_escolhe_fifo(void)
{
    int quadro;

    /* A página 128 contém dados e pilha. O Mancha não preserva o endereço
     * virtual do operando que causou uma falta de dados, então o handler não
     * consegue restaurá-la com segurança. Mantemos essa página residente e
     * substituímos apenas páginas de código. */
    for (int i=0; i<quadro_fila_fifo_quantidade; i++)
    {
        quadro = quadro_fila_fifo[i];
        if (quadro_pte(quadro) != 128)
        {
            return quadro;
        }
    }

    return -1;
}

/* */
void quadros_atualiza_lru(void)
{
    int quadro;
    int processo;
    int pagina;
    int entrada;
    int tipo;
    int *entradas;

    for (int i=0; i<quadro_fila_fifo_quantidade; i++)
    {
        quadro = quadro_fila_fifo[i];
        processo = quadro_processo(quadro);
        pagina = quadro_pte(quadro);

        if (processo < 0 || processo >= MAX_PROCESSOS ||
            tabela_processos[processo].estado == LIVRE ||
            pagina < 0 || pagina >= 256)
        {
            continue;
        }

        entradas = (int *) tabela_processos[processo].tabela_paginas;
        entrada = entradas[pagina];
        tipo = ((entrada >> 13) & 7) >> 1;

        if (tipo == 0 || (entrada & 8191) != quadro)
        {
            continue;
        }

        quadro_idade_lru[quadro - QUADRO_INICIO_LIVRE] =
            quadro_idade_lru[quadro - QUADRO_INICIO_LIVRE] >> 1;

        if ((entrada & 8192) != 0)
        {
            quadro_idade_lru[quadro - QUADRO_INICIO_LIVRE] =
                quadro_idade_lru[quadro - QUADRO_INICIO_LIVRE] | 16384;
            entradas[pagina] = entrada & ~8192;
        }
    }
}

/* Retorna a página residente com menor contador de envelhecimento. */
int quadro_escolhe_lru(void)
{
    int quadro;
    int escolhido = -1;

    for (int i=0; i<quadro_fila_fifo_quantidade; i++)
    {
        quadro = quadro_fila_fifo[i];

        /* Dados/pilha ficam residentes pela mesma limitação do handler de
         * falta descrita em quadro_escolhe_fifo(). */
        if (quadro_pte(quadro) == 128)
        {
            continue;
        }

        if (escolhido == -1 ||
            quadro_idade_lru[quadro - QUADRO_INICIO_LIVRE] <
            quadro_idade_lru[escolhido - QUADRO_INICIO_LIVRE])
        {
            escolhido = quadro;
        }
    }

    return escolhido;
}

/* Despacha a escolha da vítima para a política configurada. */
int quadro_escolhe_vitima(void)
{
    if (ALGORITMO_PAGINACAO == PAGINACAO_LRU)
    {
        return quadro_escolhe_lru();
    }

    return quadro_escolhe_fifo();
}
