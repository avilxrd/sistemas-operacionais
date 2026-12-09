#include "kernel.h"
#include "relatorio.h"

/* Lê uma palavra de código virtual por meio da tabela do processo. */
int le_palavra_codigo(int index, int endereco, int *palavra)
{
    int pagina;
    int entrada;
    int *tabela;
    int *quadro;

    if ((endereco & 1) != 0)
    {
        return -1;
    }

    pagina = (endereco >> 9) & 127;
    if (pagina < 0 || pagina >= tabela_processos[index].paginas_codigo)
    {
        return -1;
    }
 
    tabela = (int *) tabela_processos[index].tabela_paginas;
    entrada = tabela[pagina];
    if (((entrada >> 14) & 3) == 0)
    {
        return -1;
    }

    quadro = (int *) ((entrada & 8191) * 512);
    *palavra = quadro[(endereco & 511) / 2];
    return 0;
}


/* Obs: utilizei bastante AI nesta função, pois não estava entendendo o porquê
 * do erro que estava ocorrendo.*/

/* Recria a instrução que causou uma falta de dados. Para uma falta em
 * leitura/escrita de operando, o Mancha salva o IP depois da instrução.
 * Retorna  1 se o operando pertence à página de dados 0.
 * Retorna  0 se não reconhece um acesso a dados e 
 * Retorna -1 se reconhece um acesso a outra página. */
int decodifica_falta_dados(int index, int *quadro, int *ip_instrucao, int *reg_recuo, int *valor_recuo)
{
    int ip;
    int distancia;
    int inicio;
    int instrucao;
    int imediato;
    int formato;
    int operacao;
    int modo;
    int reg;
    int byte;
    int tamanho;
    int tem_memoria;
    int chamada;
    int endereco;
    int pagina_dados;

    ip = quadro[CTX_IP];
    /* Instruções com palavra imediata são verificadas primeiro. */
    for (distancia=4; distancia>=2; distancia-=2)
    {
        inicio = ip - distancia;
        if (inicio < 0 || le_palavra_codigo(index, inicio, &instrucao) != 0)
        {
            continue;
        }

        formato     = (instrucao >> 14) & 3;
        operacao    = 0;
        modo        = (instrucao >> 3) & 7;
        reg         = instrucao & 7;
        byte        = 0;
        chamada     = 0;
        tem_memoria = 0;

        if (formato == 0)
        {
            operacao = (instrucao >> 10) & 15;
            byte = (instrucao >> 9) & 1;
            if (operacao == 0  || operacao == 1 || operacao == 2  ||
                operacao == 3  || operacao == 6 || operacao == 7  ||
                operacao == 8  || operacao == 9 || operacao == 10 ||
                operacao == 11 || operacao == 14)
            {
                tem_memoria = (modo == 1 || modo == 2 || modo == 3 || modo == 5 || modo == 6);
            }
        }
        else if (formato == 1)
        {
            operacao = (instrucao >> 9) & 31;
            if (operacao == 0)
            {
                chamada = 1;
                tem_memoria = (modo == 1 || modo == 2 || modo == 3 ||
                               modo == 5 || modo == 6);
            }
            else if (operacao == 2 || operacao == 3 || operacao == 8 ||
                     operacao == 9 || operacao == 10)
            {
                tem_memoria = (modo == 1 || modo == 2 || modo == 3 || modo == 5 || modo == 6);
            }
        }
        else if (formato == 2 && ((instrucao >> 10) & 15) == 8)
        {
            tem_memoria = (modo == 1 || modo == 2 || modo == 3 || modo == 5 || modo == 6);
        }

        tamanho = (modo == 4 || modo == 5 || modo == 6) ? 4 : 2;
        if (tamanho != distancia || (!tem_memoria && !chamada))
        {
            continue;
        }

        imediato = 0;
        if (tamanho == 4 && le_palavra_codigo(index, inicio + 2, &imediato) != 0)
        {
            continue;
        }

        if (chamada && !tem_memoria)
        {
            endereco     = quadro[CTX_SP];
            *reg_recuo   = CTX_SP;
            *valor_recuo = 2;
        }
        else
        {
            if (modo == 1 || modo == 2)
            {
                endereco = quadro[reg];
            }
            else if (modo == 3)
            {
                endereco     = quadro[reg];
                *reg_recuo   = reg;
                *valor_recuo = byte ? 1 : 2;
            }
            else if (modo == 5)
            {
                endereco = imediato;
            }
            else
            {
                endereco = quadro[reg] + imediato;
            }

        }

        pagina_dados = (endereco >> 9) & 127;
        if (pagina_dados != 0)
        {
            continue;
        }

        *ip_instrucao = inicio;
        return 1;
    }

    return 0;
}

/* Conta uma excecao e encerra o processo que a provocou. */
int trata_excecao(int *quadro, int numero)
{
    registra_interrupcao(numero);

    if ((quadro[CTX_SR] & 32768) != 0 || processo_atual == -1)
    {
        console_texto("\nERRO NO KERNEL - EXCECAO ");
        console_inteiro(numero);
        console_texto(" IP=");
        console_inteiro(quadro[CTX_IP]);
        console_texto(" SR=");
        console_inteiro(quadro[CTX_SR]);
        console_texto(" processo=");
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
        int ip_instrucao;
        int reg_recuo;
        int valor_recuo;
        int falta_dados;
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

        /* Se o IP aponta para uma instrução cuja página de código já está
         * residente, ou para além do código conhecido, a falta ocorreu na
         * instrução anterior. Recria seu operando para restaurar dados. */
        if (entrada_dados == 0 &&
            (pagina >= tabela_processos[processo_atual].paginas_codigo ||
             (pagina >= 0 && pagina < MAX_PAGINAS_CODIGO &&
              entrada_codigo != 0)))
        {
            ip_instrucao = -1;
            reg_recuo = -1;
            valor_recuo = 0;
            falta_dados = decodifica_falta_dados(
                processo_atual,
                quadro,
                &ip_instrucao,
                &reg_recuo,
                &valor_recuo
            );

            if (falta_dados == 1)
            {
                resultado = carrega_pagina_dados(processo_atual);
                if (resultado == 0)
                {
                    quadro[CTX_IP] = ip_instrucao;
                    if (reg_recuo >= 0)
                    {
                        quadro[reg_recuo] = quadro[reg_recuo] + valor_recuo;
                    }
                    return 0;
                }

                console_texto("ERRO AO RESTAURAR PAGINA DE DADOS: ");
                console_inteiro(resultado);
                console_escreve('\n');
            }
        }

        if (pagina < tabela_processos[processo_atual].paginas_codigo &&
            pagina < MAX_PAGINAS_CODIGO &&
            entrada_codigo == 0)
        {
            resultado = carrega_pagina_codigo(processo_atual, pagina);
            if (resultado == 0)
            {
                return 0;
            }

            console_texto("ERRO AO CARREGAR PAGINA DE CODIGO: ");
            console_inteiro(resultado);
            console_escreve('\n');
        }

        console_texto("ERRO: FALTA DE PAGINA - PID ");
        console_inteiro(tabela_processos[processo_atual].pid);
        console_texto(" IP=");
        console_inteiro(ip);
        console_texto(" pagina=");
        console_inteiro(pagina);
        console_escreve('\n');
    }

    console_texto("ERRO: EXCECAO ");
    console_inteiro(numero);
    console_texto(" NO PID ");
    console_inteiro(tabela_processos[processo_atual].pid);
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
