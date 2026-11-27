# Trabalho 2 — Estruturas de Dados II (CMP2109) — PUC Goiás
#
#   make            compila o programa benchmark
#   make teste      confere a corretude da AVL e da Rubro-Negra
#   make rodar      roda com os parâmetros padrão e gera resultados.csv
#   make graficos   gera os gráficos a partir de resultados.csv
#   make clean      apaga o executável
#
# IMPORTANTE: compile SEMPRE com -O2 e NÃO altere as flags entre execuções
# que serão comparadas no relatório.

CC     = gcc
CFLAGS = -O2 -std=c99 -Wall -Wextra
FONTES = benchmark.c hash.c avl.c rn.c
CABEC  = comum.h hash.h avl.h rn.h

benchmark: $(FONTES) $(CABEC)
	$(CC) $(CFLAGS) $(FONTES) -o benchmark -lm

teste: benchmark
	./benchmark -t

rodar: benchmark
	./benchmark

graficos:
	python3 graficos.py resultados.csv

clean:
	rm -f benchmark benchmark.exe

.PHONY: teste rodar graficos clean
