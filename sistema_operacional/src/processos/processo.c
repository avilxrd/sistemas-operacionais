/* Gerenciamento de processos. 
 * Chamadas feitas pelo kernel em modo supervisor.
 * Os handlers atuais mantem interrupcoes externas desabilitadas durante as alteracoes. */
#include "programa.h"
#include "processo.h"
#include "escalonador.h"
#include "quadros.h"
#include "mancha.h"
#include "metricas.h"
#include "swap.h"

/* Variaveis globais */
struct Processo tabela_processos[MAX_PROCESSOS];
int processo_atual; // Indice na tabela. -1 significa nenhuma execucao de usuario.
int proximo_pid;    // Sequencia de PIDs.

int pilhas[MAX_PROCESSOS][TAMANHO_PILHA]; // Cada entrada da tabela possui uma pilha exclusiva.

void muda_estado(int index, int novo_estado)
{
    registra_estado(tabela_processos[index].registro_metricas, novo_estado);
    tabela_processos[index].estado = novo_estado;
}

void torna_pronto(int index)
{
    if (adiciona_fila(index) != 1)
    {
        return;
    }

    muda_estado(index, PRONTO);
}

/* Prepara os metadados antes de alocar os quadros do processo. */
void inicializa_recursos_paginados(int index)
{
    swap_inicializa_processo(index);
    
    tabela_processos[index].programa_id    = -1;
    tabela_processos[index].paginas_codigo =  0;
    tabela_processos[index].tabela_paginas =  0;
    tabela_processos[index].quadro_tabela  = -1;
    tabela_processos[index].quadro_dados = -1;
}

/* Zera uma página física para que o processo não receba dados antigos. */
void zera_quadro_fisico(int quadro)
{
    int *memoria;
    memoria = (int*) (quadro * 512);

    for (int j=0; j<256; j++)
    {
        memoria[j] = 0;
    }
}

/* Aloca e carrega todas as páginas de código e a página fixa de dados/pilha.
 * Retorna 0 se todas forem preparadas ou -1 se faltar algum quadro. */
int prepara_memoria_paginada(int index, struct Programa *programa)
{
    int quadro;
    int pagina;
    int *entradas;

    quadro = quadro_aloca();

    if (quadro == -1)
    {
        return -1;
    }

    tabela_processos[index].quadro_tabela = quadro;
    tabela_processos[index].tabela_paginas = quadro * 512;
    entradas = (int *) tabela_processos[index].tabela_paginas;

    for (pagina = 0; pagina < 256; pagina++)
    {
        entradas[pagina] = 0;
    }

    tabela_processos[index].paginas_codigo = programa->paginas_codigo;

    quadro = quadro_aloca();

    if (quadro == -1)
    {
        return -1;
    }

    tabela_processos[index].quadro_dados = quadro;
    zera_quadro_fisico(quadro);

    if (quadro_registra_pagina(quadro, index, 128) != 0)
    {
        return -1;
    }

    /* Dados/pilha com leitura e escrita. */
    entradas[128] = 0x8000 | quadro;

    return 0;
}

/* Expulsa a vítima da política ativa e conta a substituição concluída. */
int expulsa_quadro_vitima(void)
{
    int quadro;
    int index;
    int pagina;
    int entrada;
    int tipo;
    int resultado;
    int *entradas;

    quadro = quadro_escolhe_vitima();

    if (quadro == -1)
    {
        console_escreve('\n');
        console_escreve('V');
        console_escreve('0');
        console_escreve('\n');
        return -1;
    }

    index = quadro_processo(quadro);
    pagina = quadro_pte(quadro);

    if (index < 0 || index >= MAX_PROCESSOS ||
        tabela_processos[index].estado == LIVRE ||
        pagina < 0 || pagina >= 256)
    {
        console_escreve('\n');
        console_escreve('V');
        console_escreve('1');
        console_escreve(':');
        console_inteiro(quadro);
        console_escreve(':');
        console_inteiro(index);
        console_escreve(':');
        console_inteiro(pagina);
        console_escreve('\n');
        return -1;
    }

    entradas = (int *) tabela_processos[index].tabela_paginas;
    entrada = entradas[pagina];
    tipo = ((entrada >> 13) & 7) >> 1;

    console_escreve('\n');
    console_escreve('V');
    console_inteiro(tabela_processos[index].pid);
    console_escreve(':');
    console_inteiro(pagina);
    console_escreve(':');
    console_inteiro(quadro);
    console_escreve(':');
    console_inteiro(tipo);
    console_escreve('\n');

    if (tipo == 0 || (entrada & 8191) != quadro)
    {
        console_escreve('V');
        console_escreve('2');
        console_escreve('\n');
        return -1;
    }

    if (tipo == 3)
    {
        if (pagina != 128)
        {
            console_escreve('V');
            console_escreve('3');
            console_escreve(':');
            console_escreve('P');
            console_escreve('\n');
            return -1;
        }

        resultado = swap_salva_dados(index, quadro);
        if (resultado != 0)
        {
            console_escreve('V');
            console_escreve('3');
            console_escreve(':');
            console_inteiro(resultado);
            console_escreve('\n');
            return -1;
        }
    }

    entradas[pagina] = 0;

    if (pagina == 128)
    {
        tabela_processos[index].quadro_dados = -1;
    }

    if (quadro_libera(quadro) != 0)
    {
        console_escreve('V');
        console_escreve('4');
        console_escreve('\n');
        return -1;
    }

    registra_substituicao();
    return 0;
}

/* Aloca um quadro; se necessário, abre espaço usando a política configurada. */
int aloca_quadro_paginado(void)
{
    int quadro;

    quadro = quadro_aloca();

    if (quadro != -1)
    {
        return quadro;
    }

    if (expulsa_quadro_vitima() != 0)
    {
        return -1;
    }

    return quadro_aloca();
}

/* Carrega uma página de código ausente do disco e a mapeia como somente
 * leitura. Retorna 0 em sucesso ou -1 se a página/recursos forem inválidos. */
int carrega_pagina_codigo(int index, int pagina)
{
    struct Programa programa;
    int *entradas;
    int quadro;

    if (index < 0 || index >= MAX_PROCESSOS)
    {
        return -1;
    }

    if (tabela_processos[index].estado == LIVRE ||
        pagina < 0 ||
        pagina >= tabela_processos[index].paginas_codigo ||
        pagina >= MAX_PAGINAS_CODIGO)
    {
        return -1;
    }

    entradas = (int *) tabela_processos[index].tabela_paginas;

    /* Uma falta numa página já mapeada não é uma falta legítima de código. */
    if (entradas[pagina] != 0)
    {
        return -1;
    }

    if (programa_busca(tabela_processos[index].programa_id, &programa) != 0)
    {
        return -1;
    }

    quadro = aloca_quadro_paginado();
    if (quadro == -1)
    {
        return -1;
    }

    if (disco_le_setor(
        programa.face,
        programa.trilha,
        programa.setor_inicial + pagina,
        quadro * 512
    ) != 0)
    {
        quadro_libera(quadro);
        return -1;
    }

    if (quadro_registra_pagina(quadro, index, pagina) != 0)
    {
        quadro_libera(quadro);
        return -1;
    }

    entradas[pagina] = 0x4000 | quadro;

    registra_falta_pagina(tabela_processos[index].registro_metricas);

    return 0;
}

/*  */
int carrega_pagina_dados(int index)
{
    int quadro;
    int resultado_swap;
    int *entradas;

    if (index < 0 || index >= MAX_PROCESSOS || 
        tabela_processos[index].estado == LIVRE)
    {
        return -1;
    }

    entradas = (int *) tabela_processos[index].tabela_paginas;

    if (entradas[128] != 0)
    {
        return -1;
    }

    quadro = aloca_quadro_paginado();
    if (quadro == -1)
    {
        return -1;
    }

    resultado_swap = swap_carrega_dados(index, quadro);

    if (resultado_swap < 0)
    {
        quadro_libera(quadro);
        return -1;
    }
    if (resultado_swap == 0)
    {
        zera_quadro_fisico(quadro);
    }
    if (quadro_registra_pagina(quadro, index, 128) != 0)
    {
        quadro_libera(quadro);
        return -1;
    }

    entradas[128] = 0x8000 | quadro;
    tabela_processos[index].quadro_dados = quadro;

    registra_falta_pagina(tabela_processos[index].registro_metricas);
    
    return 0;
}

/* Monta o contexto inicial: IP virtual zero, pilha no fim da página de
 * dados, modo usuário paginado e s4 apontando para a tabela do processo. */
void configura_contexto_paginado(int index)
{
    for (int j=0; j<16; j++)
    {
        tabela_processos[index].contexto[j] = 0;
    }

    tabela_processos[index].contexto[CTX_IP] = 0;
    tabela_processos[index].contexto[CTX_SP] = 512;
    tabela_processos[index].contexto[CTX_SR] = 0x4000;
    tabela_processos[index].contexto[CTX_PT] = tabela_processos[index].tabela_paginas;
}

/* Libera código e dados conforme os quadros gravados na tabela, limpa os
 * PTEs e devolve também o quadro que contém a tabela. */
void libera_recursos_paginados(int index)
{
    int pagina;
    int entrada;
    int *entradas;

    if (tabela_processos[index].quadro_tabela >= 0)
    {
        entradas = (int *) tabela_processos[index].tabela_paginas;

        for (pagina = 0;
             pagina < tabela_processos[index].paginas_codigo;
             pagina++)
        {
            entrada = entradas[pagina];

            if (entrada != 0)
            {
                quadro_libera(entrada & 8191);
                entradas[pagina] = 0;
            }
        }

        if (tabela_processos[index].quadro_dados >= 0)
        {
            quadro_libera(tabela_processos[index].quadro_dados);
            tabela_processos[index].quadro_dados = -1;
        }

        quadro_libera(tabela_processos[index].quadro_tabela);
    }

    tabela_processos[index].programa_id    = -1;
    tabela_processos[index].paginas_codigo = 0;
    tabela_processos[index].tabela_paginas = 0;
    tabela_processos[index].quadro_tabela  = -1;
    tabela_processos[index].quadro_dados   = -1;
    swap_inicializa_processo(index);
}

/* Cria um processo a partir do catálogo e só deixa pronto depois de
 * preparar código, dados, tabela de páginas e contexto. */
int cria_processo_programa(int programa_id)
{
    int registro;
    struct Programa programa; 

    if (programa_busca(programa_id, &programa) != 0)
    {
        return -1;
    }

    if (programa.paginas_codigo <= 0 || programa.paginas_codigo > MAX_PAGINAS_CODIGO)
    {
        return -1;
    }

    for (int index=0; index<MAX_PROCESSOS; index++)
    {
        if (tabela_processos[index].estado == LIVRE)
        {
            inicializa_recursos_paginados(index);

            if (prepara_memoria_paginada(index, &programa) != 0)
            {
                libera_recursos_paginados(index);
                return -1;
            }

            registro = registra_criacao(proximo_pid);
            if (registro == -1)
            {
                libera_recursos_paginados(index);
                return -1;
            }

            tabela_processos[index].registro_metricas = registro;
            tabela_processos[index].pid               = proximo_pid;
            proximo_pid++;

            tabela_processos[index].programa_id       = programa_id;
            tabela_processos[index].pid_esperado      = 0;
            tabela_processos[index].motivo_bloqueio   = BLOQ_NENHUM;
            tabela_processos[index].prioridade        = 500;

            configura_contexto_paginado(index);
            torna_pronto(index);

            return index;
        }
    }

    return -1;
}

/* So fica PRONTO depois que todos os dados foram preparados. */
int cria_processo(int endereco_inicio)
{
    int registro;

    if (endereco_inicio == 0)
    {
        return -1;
    }

    for (int i=0; i<MAX_PROCESSOS; i++)
    {
        if (tabela_processos[i].estado == LIVRE)
        {
            registro = registra_criacao(proximo_pid);

            if (registro == -1)
            {
                return -1;
            }

            tabela_processos[i].registro_metricas = registro;
            tabela_processos[i].pid = proximo_pid;
            proximo_pid++;

            for (int j=0; j<16; j++)
            {
                tabela_processos[i].contexto[j] = 0;
            }

            inicializa_recursos_paginados(i);

            tabela_processos[i].contexto[CTX_SP] = (int) &pilhas[i][TAMANHO_PILHA];
            tabela_processos[i].contexto[CTX_IP] = endereco_inicio;

            /* S=0 e I=0: usuario sem E/S direta. D=0 permite interrupcoes externas. */
            tabela_processos[i].contexto[CTX_SR] = 0;
            tabela_processos[i].pid_esperado = 0;
            tabela_processos[i].motivo_bloqueio = BLOQ_NENHUM;
            tabela_processos[i].prioridade = 500;

            torna_pronto(i);
            
            return i;
        }
    }

    return -1;
}

/* A pilha da BIOS e reutilizada em cada interrupcao. A tabela preserva o contexto. */
void salva_contexto(int *quadro)
{
    if (processo_atual == -1)
    {
        return;
    }

    for (int i=0; i<16; i++)
    {
        tabela_processos[processo_atual].contexto[i] = quadro[i];
    }
}

/* Prepara o quadro que rete consumira. Nao altera registradores da CPU. */
void restaura_contexto(int *quadro)
{
    if (processo_atual == -1)
    {
        return;
    }

    for (int i=0; i<16; i++)
    {
        quadro[i] = tabela_processos[processo_atual].contexto[i];
    }
}

int mata_processo(int pid)
{
    if (pid == 0)
    {
        if (processo_atual == -1)
        {
            return -1;
        }

        pid = tabela_processos[processo_atual].pid;
    }

    for (int i=0; i<MAX_PROCESSOS; i++)
    {
        if (tabela_processos[i].estado != LIVRE &&
            tabela_processos[i].pid == pid)
        {
            remove_fila(i);
            libera_recursos_paginados(i);
            muda_estado(i, LIVRE);
            tabela_processos[i].pid_esperado = 0;
            tabela_processos[i].motivo_bloqueio = BLOQ_NENHUM;
            
            /* Acorda apenas quem espera esta morte, outros permanecem bloqueados. */
            for (int j=0; j<MAX_PROCESSOS; j++)
            {
                if (tabela_processos[j].estado == BLOQUEADO              &&
                    tabela_processos[j].motivo_bloqueio == BLOQ_PROCESSO &&
                    tabela_processos[j].pid_esperado == pid)
                {
                    tabela_processos[j].pid_esperado = 0;
                    tabela_processos[j].motivo_bloqueio = BLOQ_NENHUM;
                    tabela_processos[j].contexto[0] = 0;
                    console_escreve('\n');
                    console_escreve('A');
                    console_inteiro(tabela_processos[j].pid);
                    console_escreve(':');
                    console_inteiro(tabela_processos[j].contexto[CTX_IP]);
                    console_escreve(':');
                    console_inteiro(tabela_processos[j].contexto[CTX_SP]);
                    console_escreve('\n');
                    torna_pronto(j);
                }
            }
            return 0;
        }
    }
    return -1;
}

/* Registra a dependencia de processos. O escalonador sera chamado pelo tratamento da syscall. */
int espera_processo(int pid)
{
    if (processo_atual == -1)
    {
        return -1;
    }

    if (pid == tabela_processos[processo_atual].pid)
    {
        return -1;
    }

    for (int i=0; i<MAX_PROCESSOS; i++)
    {
        if (tabela_processos[i].estado != LIVRE &&
            tabela_processos[i].pid == pid)
        {
            tabela_processos[processo_atual].pid_esperado = pid;
            tabela_processos[processo_atual].motivo_bloqueio = BLOQ_PROCESSO;
            console_escreve('\n');
            console_escreve('W');
            console_inteiro(tabela_processos[processo_atual].pid);
            console_escreve(':');
            console_inteiro(tabela_processos[processo_atual].contexto[CTX_IP]);
            console_escreve(':');
            console_inteiro(tabela_processos[processo_atual].contexto[CTX_SP]);
            console_escreve('\n');
            muda_estado(processo_atual, BLOQUEADO);
            return 0;
        }
    }
    return -1;
}
