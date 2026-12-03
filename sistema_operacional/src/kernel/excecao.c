#include "kernel.h"

/* Conta uma excecao e encerra o processo que a provocou. */
int trata_excecao(int *quadro, int numero)
{
    registra_interrupcao(numero);

    if ((quadro[CTX_SR] & 32768) != 0 || processo_atual == -1)
    {
        console_escreve('\n');
        console_escreve('E');
        console_inteiro(numero);
        console_escreve(':');
        console_inteiro(quadro[CTX_IP]);
        console_escreve(':');
        console_inteiro(quadro[CTX_SR]);
        console_escreve(':');
        console_inteiro(processo_atual);
        console_escreve('\n');
        imprime_metricas();
        return -1;
    }

    if (numero == 5)
    {
        int ip;
        int pagina;
        int entrada_codigo;
        int entrada_dados;
        int resultado;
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
        entrada_codigo = -1;
        if (pagina >= 0 && pagina < 256)
        {
            entrada_codigo = entradas[pagina];
        }
        entrada_dados = entradas[128];

        /*
         * Busca de código numa PTE ausente: carrega e retorna 0.
         * Uma PTE de código já presente indica que a falta ocorreu ao
         * acessar dados; a lógica geral abaixo encerra o processo.
         */
        if (pagina < tabela_processos[processo_atual].paginas_codigo &&
            pagina < MAX_PAGINAS_CODIGO &&
            entrada_codigo == 0)
        {
            resultado = carrega_pagina_codigo(processo_atual, pagina);
            if (resultado == 0)
            {
                return 0;
            }

            console_escreve('F');
            console_escreve('C');
            console_escreve('-');
            console_inteiro(resultado);
            console_escreve('\n');
        }

        /* Se o IP pertence a uma página de código já presente e a página
         * de dados está ausente, tenta restaurar os dados expulsos. */
        if (pagina >= 0 &&
            pagina < MAX_PAGINAS_CODIGO &&
            entrada_codigo != 0 &&
            entrada_dados == 0)
        {
            resultado = carrega_pagina_dados(processo_atual);
            if (resultado == 0)
            {
                return 0;
            }

            console_escreve('F');
            console_escreve('D');
            console_escreve('-');
            console_inteiro(resultado);
            console_escreve('\n');
        }

        console_escreve('\n');
        console_escreve('F');
        console_inteiro(tabela_processos[processo_atual].pid);
        console_escreve(':');
        console_inteiro(ip);
        console_escreve(':');
        console_inteiro(pagina);
        console_escreve(':');
        console_inteiro(entrada_codigo);
        console_escreve(':');
        console_inteiro(entrada_dados);
        console_escreve('\n');
    }

    console_escreve('X');
    console_inteiro(numero);
    console_escreve(':');
    console_inteiro(processo_atual);
    console_escreve('\n');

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
