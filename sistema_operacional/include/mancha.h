#ifndef MANCHA_H
#define MANCHA_H

/* Pontes internas. Exigem supervisor e interrupcoes desabilitadas. */
/* Pontes em assembly para a BIOS. Uso interno em modo supervisor, sem trap. */
void console_escreve(int caractere);
void console_inteiro(int valor);
int console_disponivel(void);
int console_le(void);
int relogio_contador(void);
void relogio_inicia(int periodo);


#endif