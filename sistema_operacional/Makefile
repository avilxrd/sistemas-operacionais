.DEFAULT_GOAL := all

MANCHA ?= $(HOME)/Documentos/mancha
MCC = $(MANCHA)/compilador_c/bin/mcc
MONTADOR = $(MANCHA)/simulador_completo/bin/montador
SIMULADOR = $(MANCHA)/simulador_completo/bin/simulador
BIOS = $(MANCHA)/bios_mancha/src/bios.asm

.DELETE_ON_ERROR:

.PHONY: all run test

test:
	python3 testes/testa.py --mancha $(MANCHA)

all: build/meu_so.mob

build:
	mkdir -p build

# O mcc compila sistema.c 
# Todos os fontes incluídos precisam ser dependências.
build/kernel.asm: src/sistema.c \
	src/kernel/init.c \
	src/kernel/syscall.c \
	src/kernel/relogio.c \
	src/kernel/excecao.c \
	src/processos/processo.c \
	src/processos/escalonador.c \
	src/metricas/metricas.c \
	src/metricas/relatorio.c \
	programas/init.c \
	include/init.h \
	include/syscall.h \
	include/processo.h \
	include/escalonador.h \
	include/metricas.h \
	include/kernel.h \
	include/mancha.h \
	include/relatorio.h \
	$(MCC) | build
	$(MCC) -I include src/sistema.c -o $@

build/meu_so.mob: build/kernel.asm \
	src/arch/mancha/ponte.asm \
	$(BIOS) \
	$(MONTADOR)
	$(MONTADOR) $(BIOS) src/arch/mancha/ponte.asm build/kernel.asm -o $@

run: all
	$(SIMULADOR) build/meu_so.mob