/* Gerenciamento de processos. */
#include "programa.h"
#include "processo.h"
#include "escalonador.h"
#include "quadros.h"
#include "mancha.h"
#include "metricas.h"
#include "swap.h"
#include "relatorio.h"

// Tabela de processos do SO. Cada posição guarda os dados de um processo ativo ou uma vaga livre.
struct Processo tabela_processos[MAX_PROCESSOS];

// Índice do processo que está usando a CPU. Se nenhum estiver, o índice é -1.
int processo_atual;

// Identificador de processo. Valor incremental. Não está relacionado ao índice na tabela.
int proximo_pid;

// Atualiza o estado do processo e registra a transição nas métricas.
void muda_estado(int index, int novo_estado)
{
    registra_estado(tabela_processos[index].registro_metricas, novo_estado);
    // Atualiza o estado do processo.
    tabela_processos[index].estado = novo_estado;
}

// Insere um processo na fila de prontos e atualiza o seu estado.
void torna_pronto(int index)
{
    // Processo já está na fila ou erro.
    if (adiciona_fila(index) != 1)
    {
        return;
    }
    // Marca o processo como pronto.
    muda_estado(index, PRONTO);
}

// Prepara os metadados de memória para uma vaga de processo reutilizada.
void inicializa_recursos_paginados(int index)
{
    // Invalida o conteúdo do swap (lixo). 
    swap_inicializa_processo(index);
    
    // Indica que não há recursos alocados ainda.
    tabela_processos[index].programa_id    = -1;
    tabela_processos[index].paginas_codigo =  0;
    tabela_processos[index].tabela_paginas =  0;
    tabela_processos[index].quadro_tabela  = -1;
    tabela_processos[index].quadro_dados   = -1;
}

// Zera os 512 bytes de um quadro da memória.
void zera_quadro_fisico(int quadro)
{
    int *memoria;

    // Converte o número do quadro no endereço físico inicial.
    memoria = (int*) (quadro * 512);

    // Zera todas as palavras de 16 bits.
    for (int j=0; j<256; j++)
    {
        memoria[j] = 0;
    }
}

/* Reserva e prepara a tabela de páginas e a página de dados/pilha. 
 * As páginas de código são carregadas sob demanda. */
int prepara_memoria_paginada(int index, struct Programa *programa)
{
    int quadro;
    int pagina;
    int *entradas;

    // Reserva um quadro para armazenar as entradas da tabela de páginas do processo.
    quadro = quadro_aloca();

    if (quadro == -1)
    {
        console_texto("\nERRO: sem quadro disponivel para substituicao\n");
        return -1;
    }

    // Guarda o número do quadro e seu endereço físico.
    // Tabela = 512 bytes = 1 quadro.
    tabela_processos[index].quadro_tabela  = quadro;
    tabela_processos[index].tabela_paginas = quadro * 512;
    entradas                               = (int *) tabela_processos[index].tabela_paginas;

    // Zera todas as páginas ta tabela.
    for (pagina=0; pagina<256; pagina++)
    {
        entradas[pagina] = 0;
    }

    // Quantidade de páginas válidas do programa. Obtido do catálogo.
    tabela_processos[index].paginas_codigo = programa->paginas_codigo;

    // Reserva um quadro para a página virtual de dados.
    quadro = quadro_aloca();
    if (quadro == -1)
    {
        console_texto("\nERRO: metadados invalidos na vitima de pagina\n");
        return -1;
    }
    tabela_processos[index].quadro_dados = quadro;
    
    // Zera os dados. Evita ler dados de processos antigos.
    zera_quadro_fisico(quadro);

    // Quadro pertence à PTE 128. Página virtual de dados 0.
    if (quadro_registra_pagina(quadro, index, 128) != 0)
    {
        return -1;
    }

    // Página tipo 2: leitura/escrita limpa.
    entradas[128] = 0x8000 | quadro;

    return 0;
}

/* Mapeia uma página de dados somente para leitura no processo de teste.
 * Ela fica reservada, mas fora da fila de substituição, para garantir que
 * continue presente até o usuário tentar escrever nela e gerar IRQ 1. */
int prepara_pagina_somente_leitura(int index, int pagina_virtual)
{
    int quadro;
    int *entradas;
    int pte;

    if (index < 0 || index >= MAX_PROCESSOS ||
        pagina_virtual < 0 || pagina_virtual >= 128)
    {
        return -1;
    }

    entradas = (int *) tabela_processos[index].tabela_paginas;
    pte = 128 + pagina_virtual;
    if (entradas[pte] != 0)
    {
        return -1;
    }

    quadro = quadro_aloca();
    if (quadro == -1)
    {
        return -1;
    }

    zera_quadro_fisico(quadro);
    entradas[pte] = 0x4000 | quadro; /* Tipo 1: leitura, sem escrita. */
    return 0;
}

// Remove uma página para liberar o quadro físico. Retorna 0 em sucesso.
int expulsa_quadro_vitima(void)
{
    int quadro;
    int index;
    int pagina;
    int entrada;
    int tipo;
    int resultado;
    int *entradas;

    // Escolha a página vítima (conforme a política).
    quadro = quadro_escolhe_vitima();

    // Nenhum quadro paginável pode ser removido.
    if (quadro == -1)
    {
        return -1;
    }

    /* Descobre o processo e a PTE ligados à vítima. */
    index  = quadro_processo(quadro);
    pagina = quadro_pte(quadro);

    // Metadados da vítima não apontam para processo ativo.
    if (index < 0 || index >= MAX_PROCESSOS ||
        tabela_processos[index].estado == LIVRE ||
        pagina < 0 || pagina >= 256)
    {
        return -1;
    }

    // Acessa a tabela de páginas do processo dono do quadro.
    entradas = (int *) tabela_processos[index].tabela_paginas;
    entrada  = entradas[pagina];
    
    // Tipo da PTE. Bits 15 e 14.
    tipo = ((entrada >> 13) & 7) >> 1;

    // Tipo 0: ausente. Quadro diferente: inconsistência entre PTE e metadados.
    if (tipo == 0 || (entrada & 8191) != quadro)
    {
        console_texto("\nERRO: tabela de paginas inconsistente\n");
        return -1;
    }

    // Tipo 3: página modificada.
    // Apenas a página de dados tem área de swap.
    if (tipo == 3)
    {
        if (pagina != 128)
        {
            console_texto("\nERRO: pagina modificada sem area de swap\n");
            return -1;
        }

        // Salva dados antes de liberar.
        resultado = swap_salva_dados(index, quadro);
        if (resultado != 0)
        {
            console_texto("\nERRO: falha ao gravar pagina modificada no swap\n");
            return -1;
        }
    }

    // Marca a página como ausente.
    entradas[pagina] = 0;

    // Se for dados, registra que não há mais quadro de dados.
    if (pagina == 128)
    {
        tabela_processos[index].quadro_dados = -1;
    }

    // Devolve o quadro.
    if (quadro_libera(quadro) != 0)
    {
        console_texto("\nERRO: nao foi possivel liberar quadro vitima\n");
        return -1;
    }

    // Registra a substituição.
    registra_substituicao();
    return 0;
}

/* Aloca um quadro para carregar página.
 * Se não há quadro livre, expulsa uma página e tenta novamente. */
int aloca_quadro_paginado(void)
{
    int quadro;

    // Tenta usar quadro livre.
    quadro = quadro_aloca();

    if (quadro != -1)
    {
        return quadro;
    }

    // Sem quadro livre. Libera um ocupado (FIFO ou LRU).
    if (expulsa_quadro_vitima() != 0)
    {
        return -1;
    }

    // Tenta alocar o quadro que foi liberado. 
    return quadro_aloca();
}

/* Carrega uma página de código ausente do disco e mapeia como somente
 * leitura. Retorna 0 em sucesso. */
int carrega_pagina_codigo(int index, int pagina)
{
    struct Programa programa;
    int *entradas;
    int quadro;

    // Valida índice
    if (index<0 || index>=MAX_PROCESSOS)
    {
        return -1;
    }

    // Rejeita processos livres, páginas fora do programa e índices fora do limite.
    if (tabela_processos[index].estado == LIVRE ||
        pagina < 0 ||
        pagina >= tabela_processos[index].paginas_codigo ||
        pagina >= MAX_PAGINAS_CODIGO)
    {
        return -1;
    }

    // Tabela de páginas do processo.
    entradas = (int *) tabela_processos[index].tabela_paginas;

    // PTE deve estar ausente.
    if (entradas[pagina] != 0)
    {
        return -1;
    }

    // Busca no catálogo a localização em disco.
    if (programa_busca(tabela_processos[index].programa_id, &programa) != 0)
    {
        return -1;
    }

    // Reserva um quadro. Pode expulsar outra página se
    quadro = aloca_quadro_paginado();
    if (quadro == -1)
    {
        return -1;
    }

    // Lê o setor correspondente à página para o quadro físico.
    if (disco_le_setor(
        programa.face,
        programa.trilha,
        programa.setor_inicial + pagina,
        quadro * 512) != 0)
    {
        quadro_libera(quadro);
        return -1;
    }

    // Registra nos metadados qual processo e PTE usam este quadro.
    if (quadro_registra_pagina(quadro, index, pagina) != 0)
    {
        quadro_libera(quadro);
        return -1;
    }

    // Mapeia o código como tipo 1: somente leitura.
    entradas[pagina] = 0x4000 | quadro;

    // Conta a falta atendida.
    registra_falta_pagina(tabela_processos[index].registro_metricas);

    return 0;
}

/*  */
int carrega_pagina_dados(int index)
{
    int quadro;
    int resultado_swap;
    int *entradas;

    // Só restaura para posição válida e processo ativo.
    if (index < 0 || index >= MAX_PROCESSOS || 
        tabela_processos[index].estado == LIVRE)
    {
        return -1;
    }

    // Tabela de páginas do processo.
    entradas = (int *) tabela_processos[index].tabela_paginas;

    // Página deve estar ausente.
    if (entradas[128] != 0)
    {
        return -1;
    }

    // Reserva quadro livre, pode ser necessário expulsar.
    quadro = aloca_quadro_paginado();
    if (quadro == -1)
    {
        return -1;
    }

    // Tenta restaurar a página a partir do swap.
    //  1: havia cópia e foi lida.
    //  0: não havia cópia.
    // -1: erro
    resultado_swap = swap_carrega_dados(index, quadro);

    if (resultado_swap < 0)
    {
        quadro_libera(quadro);
        return -1;
    }

    // Não havia cópia: dados não preservados. Inicializa com zeros.
    if (resultado_swap == 0)
    {
        zera_quadro_fisico(quadro);
    }

    // Agora o quadro contém a PTE 128.
    if (quadro_registra_pagina(quadro, index, 128) != 0)
    {
        quadro_libera(quadro);
        return -1;
    }

    // Restaurou cópia: mantém tipo 3 (modificada).
    if (resultado_swap == 1)
    {
        entradas[128] = 0xC000 | quadro;
    }
    // Criada com zeros: mantém tipo 2 (leitura/escrita limpa).
    else
    {
        entradas[128] = 0x8000 | quadro;
    }

    // Guarda o quadro físico usado pelos dados/pilha.
    tabela_processos[index].quadro_dados = quadro;

    // Conta a falta.
    registra_falta_pagina(tabela_processos[index].registro_metricas);    
    return 0;
}

/* Prepara o estado de registradores com que o processo começarà. */
void configura_contexto_paginado(int index)
{
    // Zera todos os registradores.
    for (int j=0; j<16; j++)
    {
        tabela_processos[index].contexto[j] = 0;
    }

    tabela_processos[index].contexto[CTX_IP] = 0;      // Endereço virtual 0.
    tabela_processos[index].contexto[CTX_SP] = 512;    // Pilha decrementa do topo.
    tabela_processos[index].contexto[CTX_SR] = 0x4000; // Paginação ativada (P=1).

    // Ao restaurar o contexto, s4/CTX_PT aponta para a tabela de páginas do processo.
    tabela_processos[index].contexto[CTX_PT] = tabela_processos[index].tabela_paginas;
}

/* Libera os quadros associados ao processo e limpa os metadados.
 * Também invalida o swap da vaga. */
void libera_recursos_paginados(int index)
{
    int entrada;
    int *entradas;

    // Tabela de páginas foi alocada.
    if (tabela_processos[index].quadro_tabela >= 0)
    {
        entradas = (int *) tabela_processos[index].tabela_paginas;

        // Libera todos os quadros mapeados nas PTEs de código e de dados.
        // Isso inclui a página extra somente leitura do teste de proteção.
        for (int pagina=0; pagina<256; pagina++)
        {
            entrada = entradas[pagina];

            if (entrada != 0)
            {
                // 13 bits inferiores. Número do quadro físico.
                quadro_libera(entrada & 8191);
                entradas[pagina] = 0;
            }
        }

        tabela_processos[index].quadro_dados = -1;

        // Libera o quadro que armazena a tabela de páginas.
        quadro_libera(tabela_processos[index].quadro_tabela);
    }

    // Limpa os metadados da vaga.
    tabela_processos[index].programa_id    = -1;
    tabela_processos[index].paginas_codigo =  0;
    tabela_processos[index].tabela_paginas =  0;
    tabela_processos[index].quadro_tabela  = -1;
    tabela_processos[index].quadro_dados   = -1;
    
    // Evita dados de swap antigos.
    swap_inicializa_processo(index);
}

/* Cria um processo paginado a partir do ID de um programa do catálogo. Retorna o índice da tabela de processos. */
int cria_processo_programa(int programa_id)
{
    int registro;
    struct Programa programa; 

    // Busca o programa no catálogo.
    if (programa_busca(programa_id, &programa) != 0)
    {
        return -1;
    }

    // Rejeita programas sem código ou muito grandes.
    if (programa.paginas_codigo <= 0 || programa.paginas_codigo > MAX_PAGINAS_CODIGO)
    {
        return -1;
    }

    // Procura uma entrada livre na tabela de processos.
    for (int index=0; index<MAX_PROCESSOS; index++)
    {
        // Entrada livre.
        if (tabela_processos[index].estado == LIVRE)
        {
            // Limpa metadados anteriores e prepara tabela e dados/pilha.
            inicializa_recursos_paginados(index);

            // Se falhar, devolve os recursos alocados.
            if (prepara_memoria_paginada(index, &programa) != 0)
            {
                libera_recursos_paginados(index);
                return -1;
            }

            /* TESTE_EXCECAO_1 escreve nesta página presente e somente leitura. */
            if (programa_id == TESTE_EXCECAO_1 &&
                prepara_pagina_somente_leitura(index, 1) != 0)
            {
                libera_recursos_paginados(index);
                return -1;
            }

            // Reserva uma entrada permanente no histórico de métricas.
            registro = registra_criacao(proximo_pid);
            if (registro == -1)
            {
                libera_recursos_paginados(index);
                return -1;
            }

            // Associa o registro e atribui um PID.
            tabela_processos[index].registro_metricas = registro;
            tabela_processos[index].pid               = proximo_pid;
            proximo_pid++;

            // Guarda informações de execução e espera.
            tabela_processos[index].programa_id       = programa_id;
            tabela_processos[index].pid_esperado      = 0;
            tabela_processos[index].motivo_bloqueio   = BLOQ_NENHUM;
            tabela_processos[index].prioridade        = 500;

            // Monta contexto inicial e adiciona o processo na fila.
            configura_contexto_paginado(index);
            torna_pronto(index);

            return index;
        }
    }

    return -1;
}

/* Copia o quadro temporário da interrupção para o contexto do processo. */
void salva_contexto(int *quadro)
{
    if (processo_atual == -1)
    {
        return;
    }

    // Guarda os registradores para manter o contexto.
    for (int i=0; i<16; i++)
    {
        tabela_processos[processo_atual].contexto[i] = quadro[i];
    }
}

/* Copia para o quadro temporário o contexto do processo escolhido. 
 * O rete restaura esses registradores. */
void restaura_contexto(int *quadro)
{
    if (processo_atual == -1)
    {
        return;
    }

    // Prepara as palavras para restaurar.
    for (int i=0; i<16; i++)
    {
        quadro[i] = tabela_processos[processo_atual].contexto[i];
    }
}

/* Encerra o processo pelo PID. PID = 0 é o próprio processo. */
int mata_processo(int pid)
{
    if (pid == 0)
    {
        // Não há processo atual.
        if (processo_atual == -1)
        {
            return -1;
        }

        // Converte o 0 para o PID do chamador.
        pid = tabela_processos[processo_atual].pid;
    }

    // Percorre os processos.
    for (int i=0; i<MAX_PROCESSOS; i++)
    {
        if (tabela_processos[i].estado != LIVRE &&
            tabela_processos[i].pid == pid)
        {
            // Remove da fila se estiver pronto.
            remove_fila(i);

            // Libera páginas, tabela de páginas e estado de swap.
            libera_recursos_paginados(i);

            // Marca a vaga como livre e limpa dados de bloqueio.
            muda_estado(i, LIVRE);
            tabela_processos[i].pid_esperado = 0;
            tabela_processos[i].motivo_bloqueio = BLOQ_NENHUM;
            
            // Acorda os processos que aguardam por este.
            for (int j=0; j<MAX_PROCESSOS; j++)
            {
                if (tabela_processos[j].estado == BLOQUEADO              &&
                    tabela_processos[j].motivo_bloqueio == BLOQ_PROCESSO &&
                    tabela_processos[j].pid_esperado == pid)
                {
                    // Limpa a dependencia e prepara o retorno de so_espera_proc().
                    tabela_processos[j].pid_esperado = 0;
                    tabela_processos[j].motivo_bloqueio = BLOQ_NENHUM;
                    tabela_processos[j].contexto[0] = 0;

                    // Coloca o processo acordado na fila de prontos.
                    torna_pronto(j);
                }
            }
            return 0; // Sucesso.
        }
    }
    return -1;
}

/* Bloqueia o processo atual até o processo com o PID indicado terminar. */
int espera_processo(int pid)
{
    // Precisa ter um processo atual.
    if (processo_atual == -1)
    {
        return -1;
    }

    // Não pode esperar por si mesmo.
    if (pid == tabela_processos[processo_atual].pid)
    {
        return -1;
    }

    // Procura o processo alvo entre os ativos. 
    for (int i=0; i<MAX_PROCESSOS; i++)
    {
        if (tabela_processos[i].estado != LIVRE &&
            tabela_processos[i].pid == pid)
        {
            // Registra quem deve terminar para acordar o caller.
            tabela_processos[processo_atual].pid_esperado = pid;
            tabela_processos[processo_atual].motivo_bloqueio = BLOQ_PROCESSO;

            // Processo só continuará ao acordar.
            muda_estado(processo_atual, BLOQUEADO);
            return 0;
        }
    }
    return -1;
}

// /* Legado: cada posição da tabela de processos tinha uma pilha de 128 palavras. */
// int pilhas[MAX_PROCESSOS][TAMANHO_PILHA]; // Cada entrada da tabela possui uma pilha exclusiva.

// /* Legado: cria um processo sem paginação. Recebe o endereço da função em que o processo começa. */
// int cria_processo(int endereco_inicio)
// {
//     int registro;

//     if (endereco_inicio == 0)
//     {
//         return -1;
//     }

//     // Procura uma vaga livre na tabela de processos.
//     for (int i=0; i<MAX_PROCESSOS; i++)
//     {
//         // Vaga livre.
//         if (tabela_processos[i].estado == LIVRE)
//         {
//             registro = registra_criacao(proximo_pid);
//             if (registro == -1)
//             {
//                 return -1;
//             }

//             // Associa o registro ao processo.
//             tabela_processos[i].registro_metricas = registro;
//             tabela_processos[i].pid = proximo_pid;
//             proximo_pid++;

//             // Inicializa o contexto que será restaurado pela CPU.
//             for (int j=0; j<16; j++)
//             {
//                 tabela_processos[i].contexto[j] = 0;
//             }

//             // Limpa metadados.
//             inicializa_recursos_paginados(i);

//             // Usa a pilha antiga da vaga. 
//             tabela_processos[i].contexto[CTX_SP] = (int) &pilhas[i][TAMANHO_PILHA];
            
//             // IP aponta para a função.
//             tabela_processos[i].contexto[CTX_IP] = endereco_inicio;

//             // Inicia em modo usuário, sem paginação e sem I/O direto.
//             tabela_processos[i].contexto[CTX_SR] = 0;

//             // Inicializa dados de espera e prioridade.
//             tabela_processos[i].pid_esperado = 0;
//             tabela_processos[i].motivo_bloqueio = BLOQ_NENHUM;
//             tabela_processos[i].prioridade = 500;

//             // Coloca o processo na fila de prontos.
//             torna_pronto(i);
            
//             // Retorna o índice do processo.
//             return i;
//         }
//     }
 
//     return -1;
// }
