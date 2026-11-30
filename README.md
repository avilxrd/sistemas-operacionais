# Sistemas Operacionais
Miguel Avila de Oliveira

## Convenção inicial do disco de programas (T3, passo 1)

O catálogo inicial é fixo e cada programa começa em um setor próprio da
unidade 0, face 0, trilha 0. O setor tem 512 bytes (uma página Mancha):

| ID | Face | Trilha | Setor inicial | Páginas de código |
|---|---:|---:|---:|---:|
| `TESTE_A` | 0 | 0 | 0 | 1 |
| `TESTE_B` | 0 | 0 | 1 | 1 |

Os fontes em `sistema_operacional/programas/usuario/` são compilados e
montados isoladamente, sem `.org`; `mob2bin` os achata em setores de 512
bytes, e `build/disco.img` concatena os setores na ordem do catálogo. Este
catálogo é uma convenção de build para o T3; a leitura pelo SO será ligada
à criação de processos no passo seguinte.

## Trabalho 1
Para implementar o código que gera um número aleatório a minha ideia inicial era de usar o relogio do processador para obter uma seed aleatória, porém ele não estava incrementando. 

Para contornar o problema do relogio, implementei um laço de repetição que incrementa o registrador `r4` a cada iteração, e ao enviar algum dado para o processador via simulador o laço é interrompido e o valor atual do registrador `r4` é utilizado como seed para gerar um número aleatório (0 a 99) diferente a cada execução do programa.

Com a seed gerada, é aplicado o algorítmo LGC clássico, já utilizado em várias aplicações.
