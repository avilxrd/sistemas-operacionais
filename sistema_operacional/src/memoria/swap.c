#include "swap.h"
#include "processo.h"
#include "mancha.h"

// Localização reservada no disco.
#define SWAP_FACE 1
#define SWAP_TRILHA 0
#define SWAP_SETOR_INICIAL 0

// Indica se cada processo tem uma cópia dos dados no swap.
int swap_dados_validos[MAX_PROCESSOS];

/* Prepara a vaga pra um processo novo. */
void swap_inicializa_processo(int index)
{
    // Ignora índices fora da tabela.
    if (index < 0 || index >= MAX_PROCESSOS)
    {
        return;
    }

    // Ainda não há cópia válida dos dados do processo.
    swap_dados_validos[index] = 0;
}
 
/* Grava no swap a página de dados modificada que está no quadro físico. 0 em caso de sucesso. */
int swap_salva_dados(int index, int quadro)
{
    // Confere o índice do processo e o número do quadro.
    if (index<0 || index >= MAX_PROCESSOS || quadro<0)
    {
        return -1;
    }

    // Cada processo usa um setor reservado (setor_inicial + índice).
    // quadro*512 = endereço físico inicial.
    if (disco_escreve_setor(
        SWAP_FACE,
        SWAP_TRILHA,
        SWAP_SETOR_INICIAL + index,
        quadro*512) != 0)
    {
        // Só marca como válido se a BIOS confirmou a escrita.
        return -1;
    }

    swap_dados_validos[index] = 1;
    return 0;
}

/* Restaura no quadro físico a página de dados salva no swap. */
int swap_carrega_dados(int index, int quadro)
{
    // Confere índice do processo e número do quadro destino.
    if (index < 0 || index >= MAX_PROCESSOS || quadro < 0)
    {
        return -1;
    }

    // Sem cópia no disco o caller deve iniciar a página zerada.
    if (swap_dados_validos[index] == 0)
    {
        return 0;
    }

    // Lê o setor do processo para o início do quadro físico.
    if (disco_le_setor(
        SWAP_FACE,
        SWAP_TRILHA,
        SWAP_SETOR_INICIAL + index,
        quadro * 512) != 0)
    {
        return -1;
    }

    // Página restaurada.
    return 1;
}
