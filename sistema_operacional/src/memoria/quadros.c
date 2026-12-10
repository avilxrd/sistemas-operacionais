#include "quadros.h"
#include "processo.h"

#define BITS_POR_PALAVRA 16
#define PALAVRAS_BITMAP  7

// Quadros físicos vão de 64 a 103
#define QUADROS_COM_METADADOS 40
#define QUADRO_INICIO_LIVRE 64
#define QUADRO_INICIO_PILHAS 104

// Número máximo de páginas que podem entrar na FIFO.
#define MAX_QUADROS_PAGINAVEIS 40

// Idade aproximada de cada quadro para LRU
int quadro_idade_lru[QUADROS_COM_METADADOS];

// Bitmap. Sete palavras de 16 bits -> 112 quadros.
int quadros_bitmap[PALAVRAS_BITMAP];

// Primeiro quadro que pode ser entregue a processos.
int quadros_primeiro_livre;
int quadros_cursor;

// Metadados por quadro. Processo dono e PTE associada.
int quadro_dono_processo[QUADROS_COM_METADADOS];
int quadro_indice_pte[QUADROS_COM_METADADOS];
 
// Fila dos quadros com páginas.
int quadro_fila_fifo[MAX_QUADROS_PAGINAVEIS];
int quadro_fila_fifo_quantidade; // Posicoes ocupadas.

// Verifica se o quadro está marcado como ocupado no bitmap.
int quadros_ocupado(int quadro)
{
    // 1 palavra = 16 quadros.
    // Calcula em qual palavra e em qual bit está o quadro.
    int palavra = quadro / BITS_POR_PALAVRA;
    int bit     = quadro % BITS_POR_PALAVRA;
    int mascara = 1 << bit;

    // Retorna diferente de zero se o bit está ligado.
    return (quadros_bitmap[palavra] & mascara) != 0;
}

// Marca um quadro como ocupado no bitmap.
void quadros_marca(int quadro)
{
    int palavra = quadro / BITS_POR_PALAVRA;
    int bit     = quadro % BITS_POR_PALAVRA;
    int mascara = 1 << bit;

    // Liga o bit do quadro sem modificar os outros bits.
    quadros_bitmap[palavra] = quadros_bitmap[palavra] | mascara;
}

// Marca um quadro como livre no bitmap.
void quadros_desmarca(int quadro)
{
    int palavra = quadro / BITS_POR_PALAVRA;
    int bit     = quadro % BITS_POR_PALAVRA;
    int mascara = 1 << bit;

    // Desliga o bit do quadro sem modificar os outros bits.
    quadros_bitmap[palavra] = quadros_bitmap[palavra] & ~mascara;
}

// Inicializa bitmap, metadados e limites.
void quadros_inicializa(int primeiro_livre)
{
    // Nenhuma página registrada na FIFO ainda.
    quadro_fila_fifo_quantidade = 0;

    // Começa com todos os quadros livres no bitmap.
    for (int i=0; i<PALAVRAS_BITMAP; i++)
    {
        quadros_bitmap[i] = 0;
    }

    // Inicializa os metadados dos quadros.
    for (int i=0; i<QUADROS_COM_METADADOS; i++)
    {
        quadro_dono_processo[i] = -1;
        quadro_indice_pte[i]    = -1;
        quadro_idade_lru[i]     = 0;
    }

    // Limita o início da região.
    if (primeiro_livre < QUADRO_INICIO_LIVRE)
    {
        primeiro_livre = QUADRO_INICIO_LIVRE;
    }

    if (primeiro_livre > QUADRO_INICIO_PILHAS)
    {
        primeiro_livre = QUADRO_INICIO_PILHAS;
    }

    // Primeiro quadro permitido.
    quadros_primeiro_livre = primeiro_livre;
    quadros_cursor = primeiro_livre;

    // Reserva todos os quadros anteriores.
    for (int i=0; i<primeiro_livre; i++)
    {
        quadros_marca(i);
    }
}

// Procura e reserva um quadro físico livre.
int quadro_aloca(void)
{
    int inicio, fim;

    // Busca do cursor até o fim. Se necessário faz uma busca do início permitido até o cursor.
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
                // Reserva o quadro encontrado e limpa metadados antigos.
                quadros_marca(quadro);
                quadro_dono_processo[quadro - QUADRO_INICIO_LIVRE] = -1;
                quadro_indice_pte[quadro - QUADRO_INICIO_LIVRE] = -1;
                quadro_idade_lru[quadro - QUADRO_INICIO_LIVRE] = 0;

                // Move o cursor para o próximo quadro, voltando ao início quando chega ao limite da região.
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

/* Libera um quadro ocupado e remove os seus metadados de paginas. */
int quadro_libera(int quadro)
{
    int posicao;

    // Só libera quadros dentro da região permitida.
    if (quadro < quadros_primeiro_livre || quadro >= QUADRO_INICIO_PILHAS)
    {
        return -1;
    }

    // Não libera quadro livre.
    if (!quadros_ocupado(quadro))
    {
        return -1;
    }

    // Se o quadro pertence à uma página, remove-o da fila FIFO.
    if (quadro_dono_processo[quadro - QUADRO_INICIO_LIVRE] != -1)
    {
        for (posicao=0; posicao<quadro_fila_fifo_quantidade; posicao++)
        {
            if (quadro_fila_fifo[posicao] == quadro)
            {
                break;
            }
        }

        // Desloca os quadros seguintes para fechar o espaço da fila.
        for (int i=posicao; i<quadro_fila_fifo_quantidade-1; i++)
        {
            quadro_fila_fifo[i] = quadro_fila_fifo[i+1];
        }

        if (posicao < quadro_fila_fifo_quantidade)
        {
            quadro_fila_fifo_quantidade--;
        }
    }

    // Marca o quadro como livre e apaga os seus metadados.
    quadros_desmarca(quadro);
    quadro_dono_processo[quadro - QUADRO_INICIO_LIVRE] = -1;
    quadro_indice_pte[quadro - QUADRO_INICIO_LIVRE] = -1;
    quadro_idade_lru[quadro - QUADRO_INICIO_LIVRE] = 0;

    // Permite que a próxima alocação considere esse quadro novamente.
    if (quadro < quadros_cursor)
    {
        quadros_cursor = quadro;
    }

    return 0;
}

/* Associa um quadro ocupado a uma PTE de um processo e o adiciona na fila */
int quadro_registra_pagina(int quadro, int processo, int pte)
{
    int indice;

    // Valida o quadro, índice, PTE e ocupação.
    if (quadro   < QUADRO_INICIO_LIVRE || quadro >= QUADRO_INICIO_PILHAS ||
        processo < 0 || processo >= MAX_PROCESSOS || 
        pte      < 0 || pte      >= 256           || !quadros_ocupado(quadro))
    {
        return -1;
    }

    // Metadados usam índice relativo à região que começa no quadro 64.
    indice = quadro - QUADRO_INICIO_LIVRE;

    // Não registra duas páginas no mesmo quadro nem excede a fila.
    if (quadro_dono_processo[indice] != -1 || quadro_fila_fifo_quantidade >= MAX_QUADROS_PAGINAVEIS)
    {
        return -1;
    }

    // Acrescenta o quadro ao fim da fila FIFO.
    quadro_fila_fifo[quadro_fila_fifo_quantidade] = quadro;
    quadro_fila_fifo_quantidade++;

    // Guarda o dono do quadro e sua PTE. A idade LRU começa em 0.
    quadro_dono_processo[indice] = processo;
    quadro_indice_pte[indice] = pte;
    quadro_idade_lru[indice] = 0;
    return 0;
}

// Retorna o índice do processo dono do quadro.
int quadro_processo(int quadro)
{
    if (quadro < QUADRO_INICIO_LIVRE || quadro >= QUADRO_INICIO_PILHAS)
    {
        return -1;
    }

    return quadro_dono_processo[quadro - QUADRO_INICIO_LIVRE];
}

// Retorna o índice da PTE associada ao quadro.
int quadro_pte(int quadro)
{
    if (quadro < QUADRO_INICIO_LIVRE || quadro >= QUADRO_INICIO_PILHAS)
    {
        return -1;
    }

    return quadro_indice_pte[quadro - QUADRO_INICIO_LIVRE];
}

/* Escolhe o primeiro quadro registrado. */
int quadro_escolhe_fifo(void)
{
    if (quadro_fila_fifo_quantidade == 0)
    {
        return -1;
    }

    return quadro_fila_fifo[0];
}

/* Atualiza a idade LRU aproximada de cada página. Chamado periodicamente pelo relogio. */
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

        // Ignora metadados inválidos, processos encerrados ou PTE inválida.
        if (processo < 0 || processo >= MAX_PROCESSOS ||
            tabela_processos[processo].estado == LIVRE ||
            pagina < 0 || pagina >= 256)
        {
            continue;
        }

        // Consulta a PTE para confirmar que ela ainda aponta para este quadro.
        entradas = (int *) tabela_processos[processo].tabela_paginas;
        entrada = entradas[pagina];
        tipo = ((entrada >> 13) & 7) >> 1;

        if (tipo == 0 || (entrada & 8191) != quadro)
        {
            continue;
        }

        // Envelhece a idade. Páginas não acessadas perdem peso com o tempo.
        quadro_idade_lru[quadro - QUADRO_INICIO_LIVRE] = quadro_idade_lru[quadro - QUADRO_INICIO_LIVRE] >> 1;

        // Se a CPU marcou a página como acessada: injeta um bit alto na idade e limpa o bit para medir acessos no próximo intervalo.
        if ((entrada & 8192) != 0)
        {
            quadro_idade_lru[quadro - QUADRO_INICIO_LIVRE] = quadro_idade_lru[quadro - QUADRO_INICIO_LIVRE] | 16384;
            entradas[pagina] = entrada & ~8192;
        }
    }
}

/* LRU aproximadop escolhe o quadro com a menor idade registrada. */
int quadro_escolhe_lru(void)
{
    int quadro;
    int escolhido;

    if (quadro_fila_fifo_quantidade == 0)
    {
        return -1;
    }

    // Começa pelo primeiro e procura uma idade menor.
    escolhido = quadro_fila_fifo[0];

    for (int i=1; i<quadro_fila_fifo_quantidade; i++)
    {
        quadro = quadro_fila_fifo[i];

        if (quadro_idade_lru[quadro - QUADRO_INICIO_LIVRE] < quadro_idade_lru[escolhido - QUADRO_INICIO_LIVRE])
        {
            escolhido = quadro;
        }
    }

    return escolhido;
}

/* Escolhe o algorítmo de substituição condigurado na compilação. */
int quadro_escolhe_vitima(void)
{
    if (ALGORITMO_PAGINACAO == PAGINACAO_LRU)
    {
        return quadro_escolhe_lru();
    }

    return quadro_escolhe_fifo();
}
