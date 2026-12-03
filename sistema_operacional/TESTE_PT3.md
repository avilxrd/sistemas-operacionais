# Testes: Paginação do S.O

**Data:** 03/12/2026
**Descrição:** testes da paginação com FIFO e LRU.

## Resumo

- Com quatro quadros disponíveis, os dois algoritmos executaram os dois processos até o fim.
- Com três quadros, a inicialização falhou com `ERRO: metadados invalidos na vitima de pagina` antes de os processos concluírem.
- A persistência de um valor em memória durante paginação foi confirmada com operações de swap de saída e retorno.
- O teste legado `make test` não é compatível com o T3 atual.

## Resultados FIFO e LRU

`Quadros`: número disponível para paginação no cenário executado. 

`Faltas A/B`: faltas de página de cada processo. 

**As substituições e faltas são calculadas na execução.**

| Algoritmo | Quadros | Resultado | Instruções simuladas | Substituições | Faltas A/B | Interrupções de página | Traps |
| ---  |------|--------|-----------|-----|----------|-----|-----|
| FIFO | 9    | Passou | 519.780   | 11  | 5  / 12  | 17  | 156 |
| FIFO | 8    | Passou | 603.520   | 32  | 10 / 28  | 38  | 156 |
| FIFO | 7    | Passou | 687.098   | 56  | 10 / 51  | 61  | 156 |
| FIFO | 6    | Passou | 678.991   | 60  | 11 / 53  | 64  | 156 |
| FIFO | 5    | Passou | 734.811   | 80  | 11 / 72  | 83  | 156 |
| LRU  | 9    | Passou | 663.906   | 37  | 37 / 6   | 43  | 156 |
| LRU  | 8    | Passou | 667.817   | 42  | 37 / 10  | 47  | 156 |
| LRU  | 7    | Passou | 802.079   | 78  | 62 / 20  | 82  | 156 |
| LRU  | 6    | Passou | 888.737   | 105 | 77 / 31  | 108 | 156 |
| LRU  | 5    | Passou | 1.448.540 | 200 | 3  / 200 | 203 | 156 |

### Limite de quadros

| Algoritmo | Quadros | Resultado |
|------|---|-------------------------------------------------------------------------|
| FIFO | 4 | Passou. Ambos os processos encerraram. 1.497.432 instruções simuladas   |
| LRU  | 4 | Passou. Ambos os processos encerraram. 3.547.357 instruções simuladas   |
| FIFO | 3 | Falhou durante a inicialização. Metadados inválidos na vítima de página |
| LRU  | 3 | Falhou durante a inicialização. Metadados inválidos na vítima de página |

**Para esta carga, 4 quadros foi o menor limite testado em que a execução terminou nos dois algoritmos.**

## Pendências

1. Confirmar a interrupção de proteção ao tentar escrever em página de código.
2. Investigar a mensagem de metadados inválidos no cenário de três quadros.