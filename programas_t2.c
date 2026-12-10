#include "init.h"
#include "syscall.h"

/* Carga longa de CPU, para evidenciar preempcoes com quantuns menores. */
void processo_cpu_longo(void)
{
    int i;
    int soma;

    soma = 0;
    for (i = 0; i < 12000; i++)
    {
        soma = (soma + i) % 1000;
    }

    so_escreve('B');
    so_escreve('0' + soma % 10);
    so_mata_proc(0);
    while (1) {}
}

/* Carga de syscalls com pouco processamento entre as chamadas. */
void processo_syscalls(void)
{
    int i;

    for (i = 0; i < 16; i++)
    {
        so_escreve('C');
    }

    so_escreve('\n');
    so_mata_proc(0);
    while (1) {}
}

/* O init faz a carga curta e cria dois filhos: tres processos no total. */
void init(void)
{
    int pid_longo;
    int pid_syscalls;
    int i;
    int soma;

    pid_longo    = so_cria_processo((int)processo_cpu_longo);
    pid_syscalls = so_cria_processo((int)processo_syscalls);

    soma = 0;
    for (i = 0; i < 1000; i++)
    {
        soma = (soma + i) % 1000;
    }
    so_escreve('A');
    so_escreve('0' + soma % 10);

    if (pid_longo > 0)    so_espera_proc(pid_longo);
    if (pid_syscalls > 0) so_espera_proc(pid_syscalls);

    so_escreve('F');
    so_escreve('\n');
    so_mata_proc(0);
    while (1) {}
}
