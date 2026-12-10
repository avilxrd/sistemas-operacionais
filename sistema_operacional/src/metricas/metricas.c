#include "metricas.h"
#include "processo.h"

/* Estado global das métricas. O histórico é separado da tabela de processos
 * e não é apagado quando uma vaga dessa tabela é reutilizada. Os tempos são
 * medidos em instruções executadas, usando o contador do temporizador. */
int total_criados;                               // Registros de processos no histórico.
int total_preemps;                               // Preempções ocorridas no sistema.
int interrupcoes[16];                            // Contagem por tipo de interrupção.
struct MetricaProcesso historico[HISTORICO_MAX]; // Histórico permanente dos processos.
struct Tempo tempo_total;                        // Tempo total em instruções.
struct Tempo tempo_ocioso;                       // Tempo em que não havia processo pronto.
int ultimo_contador;                             // Última leitura do contador do relógio.
int voltas_pendentes;                            // Controla voltas do contador do relógio.
int sistema_ocioso;                              // Indica se o intervalo atual é ocioso.
int metricas_finalizadas;                        // Evita contabilizar o relatório mais de uma vez.
int total_substituicoes;                         // Quadros de página substituídos.

/* Zera as duas partes usadas para representar um tempo. Cada bloco vale
 * 10.000 instruções; unidades guarda o resto entre 0 e 9.999. */
void tempo_zera(struct Tempo *tempo)
{
    tempo->blocos   = 0;
    tempo->unidades = 0;
}
 
/* Soma instruções ao tempo, guardando cada 10.000 unidades em blocos.
 * Dividir o incremento antes da soma evita depender de um inteiro grande. */
void tempo_soma(struct Tempo *tempo, int incremento)
{
    tempo->blocos   += incremento / 10000;
    tempo->unidades += incremento % 10000;

    if (tempo->unidades >= 10000)
    {
        tempo->unidades -= 10000;
        tempo->blocos++;
    }
}

/* Copia um valor de tempo para outra estrutura. */
void tempo_copia(struct Tempo *destino, struct Tempo *origem)
{
    destino->blocos   = origem->blocos;
    destino->unidades = origem->unidades;
}

/* Calcula fim - início e ajusta unidades quando preciso. */
void tempo_diferenca(struct Tempo *resultado, struct Tempo *fim, struct Tempo *inicio)
{
    resultado->blocos   = fim->blocos   - inicio->blocos;
    resultado->unidades = fim->unidades - inicio->unidades;

    if (resultado->unidades < 0)
    {
        resultado->unidades += 10000;
        resultado->blocos--;
    }
}

/* Acumula um tempo já calculado em outro. */
void tempo_acumula(struct Tempo *destino, struct Tempo *valor)
{
    destino->blocos += valor->blocos;
    tempo_soma(destino, valor->unidades);
}

/* Divide um tempo por uma quantidade sem converter tudo para um inteiro
 * grande. O resultado mantém a mesma representação: blocos de 10.000 e
 * quatro dígitos de unidades. */
void tempo_media(struct Tempo *resultado, struct Tempo *total, int quantidade)
{
    int resto;
    int novo_resto;
    int digito;
    int algarismo;
    int divisor;

    tempo_zera(resultado);
    if (quantidade == 0)
    {
        return;
    }

    /* Divide primeiro a parte inteira dos blocos e guarda o resto
     * para calcular as quatro casas de unidades. */
    resultado->blocos = total->blocos / quantidade;
    resto = total->blocos % quantidade;
    divisor = 1000;

    /* Produz da esquerda para a direita quatro dígitos da parte fracionária. */
    for (int i=0; i<4; i++)
    {
        novo_resto = 0;
        digito = 0;
        
        for (int j=0; j<10; j++)
        {
            if (novo_resto >= quantidade - resto)
            {
                novo_resto -= quantidade - resto;
                digito++;
            }
            else
            {
                novo_resto += resto;
            }
        }

        algarismo = (total->unidades / divisor) % 10;
        for (int j=0; j<algarismo; j++)
        {
            novo_resto++;
            if (novo_resto == quantidade)
            {
                novo_resto = 0;
                digito++;
            }
        }

        resultado->unidades = resultado->unidades * 10 + digito;
        resto = novo_resto;
        divisor /= 10;
    }
}

/* Atualiza o tempo decorrido desde a última leitura do contador.
 * numero=10 indica que esta atualização veio do handler do relógio;
 * -1 indica uma leitura normal feita pelo kernel. Como o contador volta a
 * zero ao atingir PERIODO_RELOGIO, voltas_pendentes evita contar o mesmo
 * período duas vezes quando a interrupção e uma leitura coincidem. */
void atualiza_tempo(int numero)
{
    int contador;
    int intervalo;

    if (metricas_finalizadas)
    {
        return;
    }

    contador = relogio_contador();
    intervalo = contador - ultimo_contador;

    /* O contador dá a volta ao chegar ao período configurado. */
    if (intervalo < 0)
    {
        intervalo += PERIODO_RELOGIO;
        voltas_pendentes++;
    }

    /* Se houve interrupção do relógio sem uma volta já detectada,
     * contabiliza também o período completo que acabou de passar. */
    if (numero == 10)
    {
        if (voltas_pendentes != 0)
        {
            voltas_pendentes--;
        }
        else
        {
            intervalo += PERIODO_RELOGIO;
        }
    }

    ultimo_contador = contador;
    tempo_soma(&tempo_total, intervalo);
    if (sistema_ocioso)
    {
        tempo_soma(&tempo_ocioso, intervalo);
    }
}

/* Zera os acumuladores, inicia o relógio e guarda sua leitura inicial.
 * A interrupção 0 é contabilizada como o início da operação. */
void inicializa_metricas(void)
{
    total_criados = 0;
    total_preemps = 0;
    voltas_pendentes = 0;
    sistema_ocioso = 0;
    metricas_finalizadas = 0;
    total_substituicoes = 0;

    for (int i=0; i<16; i++)
    {
        interrupcoes[i] = 0;
    }
    interrupcoes[0] = 1;

    tempo_zera(&tempo_total);
    tempo_zera(&tempo_ocioso);
    relogio_inicia(PERIODO_RELOGIO);
    ultimo_contador = relogio_contador();
}

/* Conta uma página retirada para liberar seu quadro físico. */
void registra_substituicao(void)
{
    total_substituicoes++;
}

/* Retorna o total de substituições desde o início da execução. */
int consulta_substituicoes(void)
{
    return total_substituicoes;
}

/* Cria um registro permanente para um novo PID e inicializa seus contadores.
 * Retorna o índice no histórico ou -1 quando o histórico está cheio. A vaga
 * do histórico não é liberada junto com a entrada da tabela de processos. */
int registra_criacao(int pid)
{
    int registro;

    if (total_criados == HISTORICO_MAX)
    {
        return -1;
    }

    registro = total_criados;
    historico[registro].pid = pid;
    historico[registro].estado = LIVRE;
    historico[registro].preemps = 0;
    historico[registro].respostas = 0;
    historico[registro].aguardando_resposta = 0;
    tempo_zera(&historico[registro].retorno);
    tempo_zera(&historico[registro].resposta_total);
    tempo_zera(&historico[registro].inicio_resposta);
    historico[registro].faltas_pagina = 0;

    for (int i=0; i<4; i++)
    {
        historico[registro].entradas[i] = 0;
        tempo_zera(&historico[registro].tempos[i]);
    }

    /* Marca o instante inicial para calcular criação e tempo no primeiro estado. */
    atualiza_tempo(-1);
    tempo_copia(&historico[registro].criacao, &tempo_total);
    tempo_copia(&historico[registro].inicio_estado, &tempo_total);
    total_criados++;
    return registro;
}

/* Incrementa a contagem global e a contagem do processo que sofreu preempção. */
void registra_preempcao(int registro)
{
    total_preemps++;
    historico[registro].preemps++;
}

/* Soma ao histórico o tempo passado no estado atual até este momento e
 * move o início do intervalo para o instante atual. */
void contabiliza_estado(int registro)
{
    struct Tempo intervalo;
    int estado;

    estado = historico[registro].estado;
    tempo_diferenca(&intervalo, &tempo_total, &historico[registro].inicio_estado);

    if (estado != LIVRE)
    {
        tempo_acumula(&historico[registro].tempos[estado], &intervalo);
    }
    tempo_copia(&historico[registro].inicio_estado, &tempo_total);
}

/* Registra uma transição de estado e atualiza os tempos associados.
 * Também calcula retorno e tempo de resposta quando esses eventos ocorrem.
 * Estados iguais são ignorados para não fechar intervalos inexistentes. */
void registra_estado(int registro, int novo_estado)
{
    struct Tempo intervalo;
    int anterior;

    anterior = historico[registro].estado;
    if (anterior == novo_estado)
    {
        return;
    }

    atualiza_tempo(-1);
    contabiliza_estado(registro);

    /* A entrada no estado PRONTO marca a criação efetiva do processo. */
    if (anterior == LIVRE && novo_estado == PRONTO)
    {
        tempo_copia(&historico[registro].criacao, &tempo_total);
    }

    /* Ao acordar, começa a medir quanto o processo espera para voltar à CPU. */
    if (anterior == BLOQUEADO && novo_estado == PRONTO)
    {
        tempo_copia(&historico[registro].inicio_resposta, &tempo_total);
        historico[registro].aguardando_resposta = 1;
    }

    /* Ao ser escalonado depois de acordar, fecha uma amostra de resposta. */
    if (novo_estado == EXECUTANDO && historico[registro].aguardando_resposta)
    {
        tempo_diferenca(&intervalo, &tempo_total, &historico[registro].inicio_resposta);
        tempo_acumula(&historico[registro].resposta_total, &intervalo);
        historico[registro].respostas++;
        historico[registro].aguardando_resposta = 0;
    }

    /* Ao terminar, calcula o tempo de retorno desde a criação. */
    if (novo_estado == LIVRE)
    {
        tempo_diferenca(&historico[registro].retorno, &tempo_total, &historico[registro].criacao);
        historico[registro].aguardando_resposta = 0;
    }
    else
    {
        historico[registro].entradas[novo_estado]++;
    }
    historico[registro].estado = novo_estado;
}

/* Atualiza o tempo e incrementa o contador do tipo de interrupção recebido.
 * O número corresponde ao vetor atendido pela CPU (0 a 15). */
void registra_interrupcao(int numero)
{
    atualiza_tempo(numero);
    if (numero >= 0 && numero < 16)
    {
        interrupcoes[numero]++;
    }
}

/* Atualiza o tempo até agora e define se os próximos intervalos contam
 * como tempo ocioso. A mudança vale para o intervalo seguinte. */
void registra_ociosidade(int ocioso)
{
    atualiza_tempo(-1);
    sistema_ocioso = ocioso;
}

/* Fecha as medições uma única vez, contabilizando o estado final de cada PID.
 * A trava impede que chamadas repetidas ao relatório dupliquem os tempos. */
void finaliza_metricas(void)
{
    if (metricas_finalizadas)
    {
        return;
    }

    atualiza_tempo(-1);
    metricas_finalizadas = 1;
    for (int i=0; i<total_criados; i++)
    {
        contabiliza_estado(i);
    }
}

/* Soma uma falta de página atendida ao processo, se o registro for válido.
 * O índice pertence ao histórico permanente, não à tabela de processos. */
void registra_falta_pagina(int registro)
{
    if (registro < 0 || registro >= total_criados)
    {
        return;
    }
    historico[registro].faltas_pagina++;
}
