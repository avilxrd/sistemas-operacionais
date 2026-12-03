.DEFAULT_GOAL := all

MANCHA   ?= $(HOME)/Documentos/mancha
MCC       = $(MANCHA)/compilador_c/bin/mcc
MONTADOR  = $(MANCHA)/simulador_completo/bin/montador
SIMULADOR = $(MANCHA)/simulador_completo/bin/simulador
MOB2BIN   = $(MANCHA)/simulador_completo/bin/mob2bin
BIOS      = $(MANCHA)/bios_mancha/src/bios.asm
TAM_SETOR = 512

# O disco de usuário é um catálogo simples: setor 0 = teste_a, setor 1 = teste_b.
PROGRAMAS_USUARIO = build/teste_a.bin build/teste_b.bin

.DELETE_ON_ERROR:

.PHONY: all run test disco

test:
	python3 testes/testa.py --mancha $(MANCHA)

all: build/meu_so.mob build/disco.img

build:
	mkdir -p build

build/%.asm: programas/usuario/%.c | build
	$(MCC) $< -o $@

build/%.mob: build/%.asm programas/usuario/escreve_caractere.asm
	$(MONTADOR) $^ -o $@

TAM_SETOR_TESTE_B = 2560

build/teste_b.bin: build/teste_b.mob
	$(MOB2BIN) $< $(TAM_SETOR_TESTE_B) $@

build/%.bin: build/%.mob
	$(MOB2BIN) $< $(TAM_SETOR) $@

build/disco.img: $(PROGRAMAS_USUARIO)
	cat $^ > $@

disco: build/disco.img

# O mcc compila sistema.c 
# Todos os fontes incluídos precisam ser dependências.
build/kernel.asm: src/sistema.c \
    src/kernel/init.c           \
    src/kernel/syscall.c        \
    src/kernel/relogio.c        \
    src/kernel/excecao.c        \
    src/processos/processo.c    \
    src/processos/escalonador.c \
    src/processos/catalogo.c    \
    src/metricas/metricas.c     \
    src/metricas/relatorio.c    \
    src/memoria/quadros.c       \
    src/memoria/swap.c 	        \
    programas/init.c   	        \
    include/init.h	   	        \
    include/syscall.h  	        \
    include/processo.h 	        \
    include/escalonador.h       \
    include/metricas.h          \
    include/kernel.h 	        \
    include/mancha.h 	        \
    include/relatorio.h         \
    include/quadros.h           \
    include/programa.h          \
    include/swap.h	            \
    $(MCC) | build
	$(MCC) -I include src/sistema.c -o $@

build/meu_so.mob: build/kernel.asm \
    src/arch/mancha/ponte.asm      \
    $(BIOS)                        \
    $(MONTADOR)
	$(MONTADOR) $(BIOS) src/arch/mancha/ponte.asm build/kernel.asm -o $@

run: all
	$(SIMULADOR) build/meu_so.mob -D build/disco.img
