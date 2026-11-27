/* hash.h — tabela hash com encadeamento separado e rehashing.
 * Estruturas de Dados II (CMP2109) — PUC Goiás — Trabalho 2 */
#ifndef HASH_H
#define HASH_H

typedef enum { HASH_DIVISAO, HASH_MULTIPLICACAO } FuncaoHash;

typedef struct NoHash { int chave; struct NoHash *prox; } NoHash;

typedef struct {
    NoHash   **balde;     /* vetor de m listas encadeadas              */
    int        m;         /* número de baldes                          */
    long       qtd;       /* número de chaves armazenadas              */
    FuncaoHash funcao;    /* divisão ou multiplicação (Aula 14)        */
    double     alfaMax;   /* limiar do fator de carga; 0 = sem rehash  */
    int        rehashes;  /* quantos rehashings já ocorreram           */
} Hash;

Hash  *hash_criar(int mInicial, FuncaoHash funcao, double alfaMax);
void   hash_liberar(Hash *t);

int    hash_inserir(Hash *t, int chave);   /* 1 = inseriu, 0 = já existia   */
int    hash_buscar(const Hash *t, int chave);  /* 1 = achou, 0 = não achou  */
int    hash_remover(Hash *t, int chave);   /* 1 = removeu, 0 = não existia  */

/* Copia todas as chaves para 'saida' em ordem crescente e devolve quantas.
 * A hash não guarda ordem: é preciso copiar e ORDENAR (qsort). */
long   hash_listarOrdenado(const Hash *t, int *saida);

double hash_fatorCarga(const Hash *t);
int    hash_maiorLista(const Hash *t);

#endif
