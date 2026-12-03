#include "kernel.h"

/* Conta uma excecao e encerra o processo que a provocou. */
int trata_excecao(int *quadro, int numero)
{
    registra_interrupcao(numero);
    
    if ((quadro[CTX_SR] & 32768) != 0 || processo_atual == -1)
    {
        imprime_metricas();
        return -1;
    }

    /*  */
     if (numero == 5)
    {
        int ip;
        int pagina;
        int *entradas;

        ip = quadro[CTX_IP];

        if (ip < 0)
        {
            pagina = MAX_PAGINAS_CODIGO;
        }
        else
        {
            pagina = ip / 512;
        }

        entradas =
            (int *) tabela_processos[processo_atual].tabela_paginas;

        /*
         * Busca de código numa PTE ausente: carrega e retorna 0.
         * Uma PTE de código já presente indica que a falta ocorreu ao
         * acessar dados; a lógica geral abaixo encerra o processo.
         */
        if (pagina < tabela_processos[processo_atual].paginas_codigo &&
            pagina < MAX_PAGINAS_CODIGO &&
            entradas[pagina] == 0 &&
            carrega_pagina_codigo(processo_atual, pagina) == 0)
        {
            return 0;
        }

        /* Se o IP pertence a uma página de código já presente e a página
         * de dados está ausente, tenta restaurar os dados expulsos. */
        if (pagina >= 0 &&
            pagina < MAX_PAGINAS_CODIGO &&
            entradas[pagina] != 0 &&
            entradas[128] == 0 &&
            carrega_pagina_dados(processo_atual) == 0)
        {
            return 0;
        }
    }

    salva_contexto(quadro);
    if (tabela_processos[processo_atual].pid == kernel_pid_init())
    {
        mata_processo(0);
        imprime_metricas();
        return -1;
    }

    mata_processo(0);
    so_escalona();
    if (processo_atual == -1)
    {
        return 1;
    }
    restaura_contexto(quadro);
    return 0;
}
