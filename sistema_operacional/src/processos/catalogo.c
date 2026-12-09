#include "programa.h"

#define QUANTIDADE_PROGRAMAS 2

struct Programa catalogo_programas[QUANTIDADE_PROGRAMAS] = 
{
/*  {id, face, trilha, setor_inicial, paginas_codigo} */ 
    { TESTE_A, 0, 0, 0, 1 },
    { TESTE_B, 0, 0, 1, 1 }
};

/* Procura um programa pelo ID e copia seus metadados para o chamador.  
 * Retorna 0 quando encontra e -1 quando o ID não está no catálogo. */
int programa_busca(int id, struct Programa *resultado)
{
    for (int i=0; i<QUANTIDADE_PROGRAMAS; i++)
    {
        if (catalogo_programas[i].id == id)
        {
            resultado->id             = catalogo_programas[i].id;
            resultado->face           = catalogo_programas[i].face;
            resultado->trilha         = catalogo_programas[i].trilha;
            resultado->setor_inicial  = catalogo_programas[i].setor_inicial;
            resultado->paginas_codigo = catalogo_programas[i].paginas_codigo;
            
            return 0;
        }
    }
    return -1;
}
