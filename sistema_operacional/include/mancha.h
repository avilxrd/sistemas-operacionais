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
 * Retorna 0 em sucesso ou valor diferente de 0 em erro. */
int disco_le_setor(int face, int trilha, int setor, int destino);


/* Escreve um setor do disco 0 a partir de um endereço físico baixo.
 * Retorna 0 em sucesso ou valor diferente de 0 em erro. */
int disco_escreve_setor(int face, int trilha, int setor, int origem);

#endif
