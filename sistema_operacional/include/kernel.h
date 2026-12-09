#ifndef KERNEL_H
#define KERNEL_H

int kernel_pid_init(void);

int kernel_inicio(void);
int trata_syscall(int *quadro);
int trata_relogio(int *quadro);
int trata_excecao(int *quadro, int numero);

#endif 