#include "syscall.h"
#include "kernel.h"

/* Recebe o quadro salvo pela CPU no trap 7, com um processo atual valido.
 * Retorna 0 para rete, 1 para ociosidade ou -1 para parar a maquina.
 * O resultado e separado (fica em contexto[0]) e o r0 salvo. */
int trata_syscall(int *quadro)
{
    int novo_idx;
    int chamada;
    int argumento;
    int resultado;
    
    int chamador;
    int pid_alvo;

    registra_interrupcao(7);

    salva_contexto(quadro);

    /* Guarda a entrada antes do escalonamento. */
    chamador = processo_atual;
 
    chamada   = quadro[0]; // r0 salvo: numero do servico. 
    argumento = quadro[1]; // r1 salvo: primeiro argumento. 

    resultado = -1;        // desconhecido ou sem sucesso.

    // * SYSCALL 1 ||| SO_ESCREVE
    if (chamada == SO_ESCREVE)
    {
        console_escreve(argumento);
        resultado = 0;
    }
    
    // * SYSCALL 2 ||| SO_CRIA_PROC
    if (chamada == SO_CRIA_PROC)
    {
        // novo_idx = cria_processo(argumento);
        novo_idx = cria_processo_programa(argumento);

        if (novo_idx != -1)
        {
            /* Devolve PID e nao o index */
            resultado = tabela_processos[novo_idx].pid;
        }
    }

    // * SYSCALL 3 ||| SO_MATA_PROC
    if (chamada == SO_MATA_PROC)
    {
        pid_alvo = argumento;

        if (pid_alvo == 0)
        {
            pid_alvo = tabela_processos[chamador].pid;
        }

        resultado = mata_processo(pid_alvo);

        if (resultado == 0 && pid_alvo == kernel_pid_init())
        {
            imprime_metricas();
            return -1;
        }
    }

    // * SYSCALL 4 ||| SO_ESPERA_PROC
    if (chamada == SO_ESPERA_PROC)
    {
        resultado = espera_processo(argumento);
    }

    // * SYSCALL 5 ||| SO_LE
    if (chamada == SO_LE)
    {
        if (console_disponivel() != 0)
        {
            resultado = console_le();
        }
        else
        {
            tabela_processos[chamador].motivo_bloqueio = BLOQ_LEITURA;
            tabela_processos[chamador].pid_esperado     = 0;
            muda_estado(chamador, BLOQUEADO);
            
            resultado = 0;
        }
    }

    /* Nao retorna a quem se encerrou. Bloqueado guarda
     * o resultado para quando voltar a executar. 
     * O rete recupera r0. */
    if (tabela_processos[chamador].estado != LIVRE)
    {
        tabela_processos[chamador].contexto[0] = resultado;
    }
    
    so_escalona();

    /* Sem processo pronto, a ponte entra no laco ocioso com interrupcoes. */
    if (processo_atual == -1)
    {
        return 1;
    }

    /* Pode restaurar outro processo diferente do que fez a chamada. */
    restaura_contexto(quadro);
    return 0;
}