#ifndef MANCHA_H
#define MANCHA_H

/* Pontes internas. Exigem supervisor e interrupcoes desabilitadas. */
/* Pontes em assembly para a BIOS. Uso interno em modo supervisor, sem trap. */
// Console:
void console_escreve(int caractere);
void console_inteiro(int valor);
int  console_disponivel(void);
int  console_le(void);

// Relógio: 
void relogio_inicia(int periodo);
int  relogio_contador(void);

/* Lê um setor do disco 0 para um endereço físico baixo.
 * Os argumentos são face, trilha, setor e endereço físico destino. */
void disco_le_setor(int face, int trilha, int setor, int destino);

#endif