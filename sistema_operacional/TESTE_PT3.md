# Testes: Paginação do S.O

**Data:** 03/12/2026
**Descrição:** testes da paginação com FIFO e LRU.

## Resumo

- Com quatro quadros disponíveis, os dois algoritmos executaram os dois processos até o fim.
- Com três quadros, a inicialização falhou antes de os processos concluírem.
- O teste legado `make test` não é compatível com o T3 atual.

## Resultados FIFO e LRU

`Quadros`: número disponível para paginação no cenário executado. 

`Faltas A/B`: faltas de página de cada processo. 

**As substituições e faltas são calculadas na execução.**
189 traps
| Algoritmo | Quadros | Primeiro Livre | Resultado | Instruções simuladas | Substituições | Faltas A/B | Interrupções de página |
| ---  |------|------|--------|-----------|-----|----------|-----|
| FIFO | 9    | 95    | Passou | 512.110   | 0   |  1 / 4   | 5   |
| FIFO | 8    | 96    | Passou | 527.015   | 5   |  3 / 6   | 9   |
| FIFO | 7    | 97    | Passou | 592.723   | 21  |  7 / 17  | 24  |
| FIFO | 6    | 98    | Passou | 735.307   | 56  | 13 / 47  | 60  |
| FIFO | 5    | 99    | Passou | 838.911   | 87  | 17 / 73  | 90  |
| LRU  | 9    | 95    | Passou | 512.110   | 0   |  1 / 4   | 5   |
| LRU  | 8    | 96    | Passou | 602.163   | 19  | 20 / 4   | 24  |
| LRU  | 7    | 97    | Passou | 777.914   | 55  | 22 / 38  | 60  |
| LRU  | 6    | 98    | Passou | 1.164.405 | 137 |  4 / 137 | 141 |
| LRU  | 5    | 99    | Passou | 1.992.431 | 273 |  3 / 273 | 276 |

### Limite de quadros

| Algoritmo | Quadros | Resultado |
|------|---|-------------------------------------------------------------------------|
| FIFO | 4 | Passou. Ambos os processos encerraram. 879.669 instruções simuladas     |
| LRU  | 4 | Passou. Ambos os processos encerraram. 1.594.341 instruções simuladas   |
| FIFO | 3 | Falhou durante a inicialização. Metadados inválidos na vítima de página |
| LRU  | 3 | Falhou durante a inicialização. Metadados inválidos na vítima de página |

**Para esta carga, 4 quadros foi o menor limite testado em que a execução terminou nos dois algoritmos.**