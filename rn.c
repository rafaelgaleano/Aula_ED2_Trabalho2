/* rn.c — árvore rubro-negra (Bayer, 1972; Guibas e Sedgewick, 1978),
 * na formulação de Cormen et al., "Algoritmos", cap. 13, com nó sentinela
 * NIL preto no lugar de NULL.
 *
 * Estruturas de Dados II (CMP2109) — PUC Goiás — Trabalho 2 */
#include <stdlib.h>
#include "comum.h"
#include "rn.h"

/* ---------------- criação ---------------- */

RN *rn_criar(void) {
    RN *t = malloc(sizeof *t);
    t->nil = malloc(sizeof *t->nil);
    t->nil->cor = PRETO;
    t->nil->esq = t->nil->dir = t->nil->pai = t->nil;
    t->nil->chave = 0;
    t->raiz = t->nil;
    t->qtd = 0;
    return t;
}

/* ---------------- rotações ---------------- */

static void rotEsquerda(RN *t, NoRN *x) {
    NoRN *y = x->dir;
    x->dir = y->esq;
    if (y->esq != t->nil) y->esq->pai = x;
    y->pai = x->pai;
    if (x->pai == t->nil)       t->raiz = y;
    else if (x == x->pai->esq)  x->pai->esq = y;
    else                        x->pai->dir = y;
    y->esq = x;
    x->pai = y;
    met.rotacoes++;
}

static void rotDireita(RN *t, NoRN *x) {
    NoRN *y = x->esq;
    x->esq = y->dir;
    if (y->dir != t->nil) y->dir->pai = x;
    y->pai = x->pai;
    if (x->pai == t->nil)       t->raiz = y;
    else if (x == x->pai->dir)  x->pai->dir = y;
    else                        x->pai->esq = y;
    y->dir = x;
    x->pai = y;
    met.rotacoes++;
}

/* ---------------- inserção ---------------- */

/* Corrige violações da propriedade 4 (vermelho com filho vermelho)
 * subindo a partir de z. Caso 1: tio vermelho -> recolore e sobe.
 * Casos 2 e 3: tio preto -> no máximo 2 rotações e termina. */
static void inserirCorrigir(RN *t, NoRN *z) {
    while (z->pai->cor == VERMELHO) {
        if (z->pai == z->pai->pai->esq) {
            NoRN *tio = z->pai->pai->dir;
            if (tio->cor == VERMELHO) {                     /* caso 1 */
                z->pai->cor = PRETO;
                tio->cor = PRETO;
                z->pai->pai->cor = VERMELHO;
                z = z->pai->pai;
            } else {
                if (z == z->pai->dir) {                     /* caso 2 */
                    z = z->pai;
                    rotEsquerda(t, z);
                }
                z->pai->cor = PRETO;                        /* caso 3 */
                z->pai->pai->cor = VERMELHO;
                rotDireita(t, z->pai->pai);
            }
        } else {                                            /* simétrico */
            NoRN *tio = z->pai->pai->esq;
            if (tio->cor == VERMELHO) {
                z->pai->cor = PRETO;
                tio->cor = PRETO;
                z->pai->pai->cor = VERMELHO;
                z = z->pai->pai;
            } else {
                if (z == z->pai->esq) {
                    z = z->pai;
                    rotDireita(t, z);
                }
                z->pai->cor = PRETO;
                z->pai->pai->cor = VERMELHO;
                rotEsquerda(t, z->pai->pai);
            }
        }
    }
    t->raiz->cor = PRETO;
}

int rn_inserir(RN *t, int chave) {
    NoRN *y = t->nil, *x = t->raiz;
    while (x != t->nil) {                       /* desce como numa ABB */
        met.comparacoes++;
        y = x;
        if (chave < x->chave)      x = x->esq;
        else if (chave > x->chave) x = x->dir;
        else return 0;                          /* repetida: ignora */
    }
    NoRN *z = malloc(sizeof *z);
    z->chave = chave;
    z->esq = z->dir = t->nil;
    z->pai = y;
    z->cor = VERMELHO;                          /* novo nó entra vermelho */
    if (y == t->nil)          t->raiz = z;
    else if (chave < y->chave) y->esq = z;
    else                       y->dir = z;
    inserirCorrigir(t, z);
    t->qtd++;
    return 1;
}

/* ---------------- busca ---------------- */

static NoRN *buscarNo(const RN *t, int chave) {
    NoRN *x = t->raiz;
    while (x != t->nil) {
        met.comparacoes++;
        if (chave == x->chave) return x;
        x = chave < x->chave ? x->esq : x->dir;
    }
    return t->nil;
}

int rn_buscar(const RN *t, int chave) { return buscarNo(t, chave) != t->nil; }

/* ---------------- remoção ---------------- */

/* Coloca a subárvore v no lugar da subárvore u. */
static void transplantar(RN *t, NoRN *u, NoRN *v) {
    if (u->pai == t->nil)      t->raiz = v;
    else if (u == u->pai->esq) u->pai->esq = v;
    else                       u->pai->dir = v;
    v->pai = u->pai;
}

static NoRN *minimo(const RN *t, NoRN *x) {
    while (x->esq != t->nil) x = x->esq;
    return x;
}

/* Corrige o "preto extra" carregado por x após remover um nó preto.
 * No máximo 3 rotações por remoção. */
static void removerCorrigir(RN *t, NoRN *x) {
    while (x != t->raiz && x->cor == PRETO) {
        if (x == x->pai->esq) {
            NoRN *w = x->pai->dir;                          /* irmão */
            if (w->cor == VERMELHO) {                       /* caso 1 */
                w->cor = PRETO;
                x->pai->cor = VERMELHO;
                rotEsquerda(t, x->pai);
                w = x->pai->dir;
            }
            if (w->esq->cor == PRETO && w->dir->cor == PRETO) {   /* caso 2 */
                w->cor = VERMELHO;
                x = x->pai;
            } else {
                if (w->dir->cor == PRETO) {                 /* caso 3 */
                    w->esq->cor = PRETO;
                    w->cor = VERMELHO;
                    rotDireita(t, w);
                    w = x->pai->dir;
                }
                w->cor = x->pai->cor;                       /* caso 4 */
                x->pai->cor = PRETO;
                w->dir->cor = PRETO;
                rotEsquerda(t, x->pai);
                x = t->raiz;
            }
        } else {                                            /* simétrico */
            NoRN *w = x->pai->esq;
            if (w->cor == VERMELHO) {
                w->cor = PRETO;
                x->pai->cor = VERMELHO;
                rotDireita(t, x->pai);
                w = x->pai->esq;
            }
            if (w->dir->cor == PRETO && w->esq->cor == PRETO) {
                w->cor = VERMELHO;
                x = x->pai;
            } else {
                if (w->esq->cor == PRETO) {
                    w->dir->cor = PRETO;
                    w->cor = VERMELHO;
                    rotEsquerda(t, w);
                    w = x->pai->esq;
                }
                w->cor = x->pai->cor;
                x->pai->cor = PRETO;
                w->esq->cor = PRETO;
                rotDireita(t, x->pai);
                x = t->raiz;
            }
        }
    }
    x->cor = PRETO;
}

int rn_remover(RN *t, int chave) {
    NoRN *z = buscarNo(t, chave);
    if (z == t->nil) return 0;
    NoRN *y = z, *x;
    Cor corOriginal = y->cor;
    if (z->esq == t->nil) {
        x = z->dir;
        transplantar(t, z, z->dir);
    } else if (z->dir == t->nil) {
        x = z->esq;
        transplantar(t, z, z->esq);
    } else {                                    /* dois filhos: sucessor */
        y = minimo(t, z->dir);
        corOriginal = y->cor;
        x = y->dir;
        if (y->pai == z) {
            x->pai = y;
        } else {
            transplantar(t, y, y->dir);
            y->dir = z->dir;
            y->dir->pai = y;
        }
        transplantar(t, z, y);
        y->esq = z->esq;
        y->esq->pai = y;
        y->cor = z->cor;
    }
    free(z);
    if (corOriginal == PRETO) removerCorrigir(t, x);
    t->qtd--;
    return 1;
}

/* ---------------- percurso, altura, liberação ---------------- */

static void emOrdem(const RN *t, const NoRN *p, int *saida, long *k) {
    if (p == t->nil) return;
    emOrdem(t, p->esq, saida, k);
    saida[(*k)++] = p->chave;
    emOrdem(t, p->dir, saida, k);
}

long rn_listarOrdenado(const RN *t, int *saida) {
    long k = 0;
    emOrdem(t, t->raiz, saida, &k);
    return k;
}

/* A RN não guarda altura nos nós: calculamos percorrendo (O(n)).
 * Esse cálculo é feito FORA da medição de tempo. */
static int alturaRec(const RN *t, const NoRN *p) {
    if (p == t->nil) return -1;
    int he = alturaRec(t, p->esq), hd = alturaRec(t, p->dir);
    return 1 + (he > hd ? he : hd);
}

int rn_altura(const RN *t) { return alturaRec(t, t->raiz); }

static void liberarRec(RN *t, NoRN *p) {
    if (p == t->nil) return;
    liberarRec(t, p->esq);
    liberarRec(t, p->dir);
    free(p);
}

void rn_liberar(RN *t) {
    liberarRec(t, t->raiz);
    free(t->nil);
    free(t);
}

/* ---------------- verificação (modo -t) ---------------- */

/* Devolve a altura negra da subárvore ou -1 se alguma propriedade falhar. */
static int verificarRec(const RN *t, const NoRN *p, long long limInf, long long limSup) {
    if (p == t->nil) return 1;
    if (p->chave <= limInf || p->chave >= limSup) return -1;          /* ABB */
    if (p->cor == VERMELHO &&
        (p->esq->cor == VERMELHO || p->dir->cor == VERMELHO)) return -1; /* prop. 4 */
    int be = verificarRec(t, p->esq, limInf, p->chave);
    int bd = verificarRec(t, p->dir, p->chave, limSup);
    if (be < 0 || bd < 0 || be != bd) return -1;                      /* prop. 5 */
    return be + (p->cor == PRETO);
}

int rn_verificar(const RN *t) {
    if (t->raiz->cor != PRETO || t->nil->cor != PRETO) return 0;      /* 2 e 3 */
    return verificarRec(t, t->raiz, -2147483649LL, 2147483648LL) > 0;
}
