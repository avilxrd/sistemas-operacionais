#ifndef PROGRAMA_H
#define PROGRAMA_H

#define TESTE_A 1
#define TESTE_B 2

struct PROGRAMA
{
    int id;
    int face;
    int trilha;
    int setor_inicial;
    int paginas_codigo;
};

/* Procura o ID no catálogo e copia sua descrição para o resultado.
 * Retorna 0 se encontrou o programa ou -1 se o ID não existe. */
int programa_busca(int id, struct Programa *resultado);

#endif