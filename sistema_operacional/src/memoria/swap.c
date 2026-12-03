#include "swap.h"
#include "processo.h"
#include "mancha.h"

#define SWAP_FACE 1
#define SWAP_TRILHA 0
#define SWAP_SETOR_INICIAL 0

int swap_dados_validos[MAX_PROCESSOS];

/*  */
void swap_inicializa_processo(int index)
{
    if (index < 0 || index >= MAX_PROCESSOS)
    {
        return;
    }

    swap_dados_validos[index] = 0;
}

/*  */
int swap_salva_dados(int index, int quadro)
{
    if (index < 0 || index >= MAX_PROCESSOS || quadro < 0)
    {
        return -1;
    }

    disco_escreve_setor(
        SWAP_FACE,
        SWAP_TRILHA,
        SWAP_SETOR_INICIAL + index,
        quadro*512
    );

    swap_dados_validos[index] = 1;
    return 0;
}

/*  */
int swap_carrega_dados(int index, int quadro)
{
    if (index < 0 || index >= MAX_PROCESSOS || quadro < 0)
    {
        return -1;
    }

    if (swap_dados_validos[index] == 0)
    {
        return 0;
    }

    disco_le_setor(
        SWAP_FACE,
        SWAP_TRILHA,
        SWAP_SETOR_INICIAL + index,
        quadro * 512
    );

    return 1;
}