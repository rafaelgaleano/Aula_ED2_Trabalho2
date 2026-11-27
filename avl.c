/* avl.c — árvore AVL (Adelson-Velsky e Landis, 1962).
 * Convenções iguais às da Lista 4: altura em arestas (folha = 0, vazia = -1),
 * FB = hD - hE, remoção pelo sucessor.
 *
 * Estruturas de Dados II (CMP2109) — PUC Goiás — Trabalho 2 */
#include <stdlib.h>
#include "comum.h"
#include "avl.h"

static int alt(const NoAVL *p) { return p ? p->altura : -1; }
static int maior(int a, int b) { return a > b ? a : b; }
static void atualizar(NoAVL *p) { p->altura = 1 + maior(alt(p->esq), alt(p->dir)); }
static int fb(const NoAVL *p) { return alt(p->dir) - alt(p->esq); }

/* ---------------- rotações ---------------- */

/* Rotação simples à direita em p (lado esquerdo mais alto). */
static NoAVL *rotDireita(NoAVL *p) {
    NoAVL *u = p->esq;
    p->esq = u->dir;
    u->dir = p;
    atualizar(p);
    atualizar(u);
    met.rotacoes++;
    return u;
}

/* Rotação simples à esquerda em p (lado direito mais alto). */
static NoAVL *rotEsquerda(NoAVL *p) {
    NoAVL *u = p->dir;
    p->dir = u->esq;
    u->esq = p;
    atualizar(p);
    atualizar(u);
    met.rotacoes++;
    return u;
}

/* Rebalanceia p depois de uma inserção ou remoção em uma de suas subárvores.
 * Rotação dupla = duas simples (conta 2 no contador). */
static NoAVL *balancear(NoAVL *p) {
    atualizar(p);
    int f = fb(p);
    if (f == +2) {                                  /* direita mais alta */
        if (fb(p->dir) < 0) p->dir = rotDireita(p->dir);   /* caso dupla */
        return rotEsquerda(p);
    }
    if (f == -2) {                                  /* esquerda mais alta */
        if (fb(p->esq) > 0) p->esq = rotEsquerda(p->esq);  /* caso dupla */
        return rotDireita(p);
    }
    return p;
}

/* ---------------- inserção ---------------- */

static NoAVL *inserirRec(NoAVL *p, int chave, int *inseriu) {
    if (p == NULL) {
        NoAVL *novo = malloc(sizeof *novo);
        novo->chave = chave;
        novo->altura = 0;
        novo->esq = novo->dir = NULL;
        *inseriu = 1;
        return novo;
    }
    met.comparacoes++;
    if (chave < p->chave)      p->esq = inserirRec(p->esq, chave, inseriu);
    else if (chave > p->chave) p->dir = inserirRec(p->dir, chave, inseriu);
    else return p;                                  /* repetida: ignora */
    return balancear(p);
}

int avl_inserir(AVL *a, int chave) {
    int inseriu = 0;
    a->raiz = inserirRec(a->raiz, chave, &inseriu);
    a->qtd += inseriu;
    return inseriu;
}

/* ---------------- busca (iterativa) ---------------- */

int avl_buscar(const AVL *a, int chave) {
    NoAVL *p = a->raiz;
    while (p) {
        met.comparacoes++;
        if (chave == p->chave) return 1;
        p = chave < p->chave ? p->esq : p->dir;
    }
    return 0;
}

/* ---------------- remoção ---------------- */

/* Remove o menor nó da subárvore p, devolvendo-o em *menor. */
static NoAVL *removerMenor(NoAVL *p, NoAVL **menor) {
    if (p->esq == NULL) { *menor = p; return p->dir; }
    p->esq = removerMenor(p->esq, menor);
    return balancear(p);
}

static NoAVL *removerRec(NoAVL *p, int chave, int *removeu) {
    if (p == NULL) return NULL;
    met.comparacoes++;
    if (chave < p->chave)      p->esq = removerRec(p->esq, chave, removeu);
    else if (chave > p->chave) p->dir = removerRec(p->dir, chave, removeu);
    else {
        *removeu = 1;
        NoAVL *e = p->esq, *d = p->dir;
        free(p);
        if (e == NULL) return d;
        if (d == NULL) return e;
        NoAVL *suc;                                 /* dois filhos: sucessor */
        NoAVL *novaDir = removerMenor(d, &suc);
        suc->dir = novaDir;
        suc->esq = e;
        return balancear(suc);
    }
    return balancear(p);
}

int avl_remover(AVL *a, int chave) {
    int removeu = 0;
    a->raiz = removerRec(a->raiz, chave, &removeu);
    a->qtd -= removeu;
    return removeu;
}

/* ---------------- percurso, altura, liberação ---------------- */

static void emOrdem(const NoAVL *p, int *saida, long *k) {
    if (!p) return;
    emOrdem(p->esq, saida, k);
    saida[(*k)++] = p->chave;
    emOrdem(p->dir, saida, k);
}

long avl_listarOrdenado(const AVL *a, int *saida) {
    long k = 0;
    emOrdem(a->raiz, saida, &k);
    return k;
}

int avl_altura(const AVL *a) { return alt(a->raiz); }

AVL *avl_criar(void) {
    AVL *a = malloc(sizeof *a);
    a->raiz = NULL;
    a->qtd = 0;
    return a;
}

static void liberarRec(NoAVL *p) {
    if (!p) return;
    liberarRec(p->esq);
    liberarRec(p->dir);
    free(p);
}

void avl_liberar(AVL *a) { liberarRec(a->raiz); free(a); }

/* ---------------- verificação (modo -t) ---------------- */

/* Devolve a altura real ou -2 se encontrar erro. lim* = limites de ABB. */
static int verificarRec(const NoAVL *p, long long limInf, long long limSup) {
    if (!p) return -1;
    if (p->chave <= limInf || p->chave >= limSup) return -2;
    int he = verificarRec(p->esq, limInf, p->chave);
    int hd = verificarRec(p->dir, p->chave, limSup);
    if (he == -2 || hd == -2) return -2;
    int hr = 1 + maior(he, hd);
    if (hr != p->altura) return -2;
    if (hd - he > 1 || he - hd > 1) return -2;
    return hr;
}

int avl_verificar(const AVL *a) {
    return verificarRec(a->raiz, -2147483649LL, 2147483648LL) != -2;
}
