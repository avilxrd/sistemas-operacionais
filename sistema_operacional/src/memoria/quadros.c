#include "quadros.h"

#define TOTAL_QUADROS    2048
#define BITS_POR_PALAVRA 16
#define PALAVRAS_BITMAP  128

#define QUADRO_INICIO_LIVRE 64
#define QUADRO_LIMITE_BAIXO 128
#define QUADRO_INICIO_PILHAS 104

int quadros_bitmap[PALAVRAS_BITMAP];
int quadros_primeiro_livre;
int quadros_cursor;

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
    for (int i=0; i<PALAVRAS_BITMAP; i++)
    {
        quadros_bitmap[i] = 0;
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
    if (quadro < quadros_primeiro_livre || quadro >= QUADRO_INICIO_PILHAS)
    {
        return -1;
    }

    if (!quadros_ocupado(quadro))
    {
        return -1;
    }

    quadros_desmarca(quadro);

    if (quadro < quadros_cursor)
    {
        quadros_cursor = quadro;
    }

    return 0;
}

