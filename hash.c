/* hash.c — tabela hash com encadeamento separado (Aula 15) e rehashing
 * por duplicação para o próximo primo (Aula 16).
 *
 * Funções hash (Aula 14):
 *   divisão:       h(k) = k mod m
 *   multiplicação: h(k) = floor(m * frac(k * A)),  A = (sqrt(5) - 1) / 2
 *
 * Estruturas de Dados II (CMP2109) — PUC Goiás — Trabalho 2 */
#include <stdlib.h>
#include <math.h>
#include "comum.h"
#include "hash.h"

/* ---------------- funções hash ---------------- */

static int hashDivisao(int chave, int m) {
    return (chave & 0x7FFFFFFF) % m;      /* máscara elimina o bit de sinal */
}

static int hashMultiplicacao(int chave, int m) {
    const double A = 0.6180339887498949;  /* (sqrt(5) - 1) / 2, sugestão de Knuth */
    double produto = (double)(chave & 0x7FFFFFFF) * A;
    double frac = produto - floor(produto);
    return (int)(m * frac);
}

static int h(const Hash *t, int chave) {
    return t->funcao == HASH_DIVISAO ? hashDivisao(chave, t->m)
                                     : hashMultiplicacao(chave, t->m);
}

/* ---------------- auxiliares ---------------- */

static int ehPrimo(int n) {
    if (n < 2) return 0;
    for (int i = 2; (long)i * i <= n; i++) if (n % i == 0) return 0;
    return 1;
}
static int proximoPrimo(int n) {
    while (!ehPrimo(n)) n++;
    return n;
}

Hash *hash_criar(int mInicial, FuncaoHash funcao, double alfaMax) {
    Hash *t = malloc(sizeof *t);
    t->m = proximoPrimo(mInicial);
    t->balde = calloc(t->m, sizeof(NoHash *));
    t->qtd = 0;
    t->funcao = funcao;
    t->alfaMax = alfaMax;
    t->rehashes = 0;
    return t;
}

void hash_liberar(Hash *t) {
    for (int i = 0; i < t->m; i++) {
        NoHash *p = t->balde[i];
        while (p) { NoHash *prox = p->prox; free(p); p = prox; }
    }
    free(t->balde);
    free(t);
}

/* Rehashing: novo vetor com m2 = próximo primo >= 2m; cada chave é
 * reencadeada no novo balde (h(k) muda porque m mudou). Custo O(n),
 * mas amortizado O(1) por inserção (Aula 16). */
static void rehash(Hash *t) {
    int m2 = proximoPrimo(2 * t->m);
    NoHash **novo = calloc(m2, sizeof(NoHash *));
    int mVelho = t->m;
    NoHash **velho = t->balde;
    t->m = m2;
    for (int i = 0; i < mVelho; i++) {
        NoHash *p = velho[i];
        while (p) {
            NoHash *prox = p->prox;
            int pos = h(t, p->chave);
            p->prox = novo[pos];          /* reaproveita o nó: só troca o encadeamento */
            novo[pos] = p;
            met.movidas++;
            p = prox;
        }
    }
    free(velho);
    t->balde = novo;
    t->rehashes++;
}

/* ---------------- operações ---------------- */

int hash_inserir(Hash *t, int chave) {
    int pos = h(t, chave);
    for (NoHash *p = t->balde[pos]; p; p = p->prox) {   /* evita duplicata */
        met.comparacoes++;
        if (p->chave == chave) return 0;
    }
    if (t->balde[pos] != NULL) met.colisoes++;
    NoHash *novo = malloc(sizeof *novo);
    novo->chave = chave;
    novo->prox = t->balde[pos];           /* insere no início da lista */
    t->balde[pos] = novo;
    t->qtd++;
    if (t->alfaMax > 0 && hash_fatorCarga(t) > t->alfaMax) rehash(t);
    return 1;
}

int hash_buscar(const Hash *t, int chave) {
    for (NoHash *p = t->balde[h(t, chave)]; p; p = p->prox) {
        met.comparacoes++;
        if (p->chave == chave) return 1;
    }
    return 0;
}

int hash_remover(Hash *t, int chave) {
    NoHash **pp = &t->balde[h(t, chave)];
    while (*pp) {
        met.comparacoes++;
        if ((*pp)->chave == chave) {
            NoHash *alvo = *pp;
            *pp = alvo->prox;
            free(alvo);
            t->qtd--;
            return 1;
        }
        pp = &(*pp)->prox;
    }
    return 0;
}

/* Comparador do qsort: também conta comparações, para que o custo da
 * ordenação apareça no CSV junto com o das árvores. */
static int cmpInt(const void *a, const void *b) {
    met.comparacoes++;
    int x = *(const int *)a, y = *(const int *)b;
    return (x > y) - (x < y);
}

long hash_listarOrdenado(const Hash *t, int *saida) {
    long k = 0;
    for (int i = 0; i < t->m; i++)
        for (NoHash *p = t->balde[i]; p; p = p->prox) saida[k++] = p->chave;
    qsort(saida, k, sizeof(int), cmpInt);
    return k;
}

double hash_fatorCarga(const Hash *t) { return (double)t->qtd / t->m; }

int hash_maiorLista(const Hash *t) {
    int maior = 0;
    for (int i = 0; i < t->m; i++) {
        int c = 0;
        for (NoHash *p = t->balde[i]; p; p = p->prox) c++;
        if (c > maior) maior = c;
    }
    return maior;
}
