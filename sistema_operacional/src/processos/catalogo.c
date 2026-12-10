#include "programa.h"

#define QUANTIDADE_PROGRAMAS 6

// Define metadados para os programas a serem executados.
struct Programa catalogo_programas[QUANTIDADE_PROGRAMAS] =
{
    /* id,            face, trilha, setor inicial, páginas de código */
    { TESTE_A,        0,     0,             0,                  1 },
    { TESTE_B,        0,     0,             1,                  5 },
    { TESTE_C,        0,     0,             6,                  1 },
    { TESTE_D,        0,     0,             7,                  1 },
    { TESTE_SEGFAULT, 0,     0,             8,                  1 },
    { TESTE_EXCECAO_1,0,     0,             9,                  1 }
};

/* Procura um programa pelo ID e copia seus metadados para o chamador.  
 * Retorna 0 quando encontra e -1 quando o ID não está no catálogo. */
int programa_busca(int id, struct Programa *resultado)
{
    // Percorre o catálogo.
    for (int i=0; i<QUANTIDADE_PROGRAMAS; i++)
    {
        // Encontrou o programa.
        if (catalogo_programas[i].id == id)
        {
            // Copia os metadados para o *resultado.
            resultado->id             = catalogo_programas[i].id;
            resultado->face           = catalogo_programas[i].face;
            resultado->trilha         = catalogo_programas[i].trilha;
            resultado->setor_inicial  = catalogo_programas[i].setor_inicial;
            resultado->paginas_codigo = catalogo_programas[i].paginas_codigo;        
            return 0;
        }
    }

    // Não encontrou.
    return -1;
}
