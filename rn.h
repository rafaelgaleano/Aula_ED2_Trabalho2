/* rn.h — árvore rubro-negra.
 * Propriedades:
 *   1. todo nó é vermelho ou preto;
 *   2. a raiz é preta;
 *   3. toda folha nula (NIL) é preta;
 *   4. um nó vermelho não tem filho vermelho;
 *   5. todo caminho de um nó até as folhas nulas abaixo dele passa pelo
 *      mesmo número de nós pretos (altura negra).
 * Consequência: altura <= 2 log2(n + 1).
 * Altura em ARESTAS, como na AVL (folha = 0, vazia = -1).
 * Estruturas de Dados II (CMP2109) — PUC Goiás — Trabalho 2 */
#ifndef RN_H
#define RN_H

typedef enum { PRETO = 0, VERMELHO = 1 } Cor;

typedef struct NoRN {
    int chave;
    Cor cor;
    struct NoRN *esq, *dir, *pai;
} NoRN;

typedef struct {
    NoRN *raiz;
    NoRN *nil;      /* sentinela: representa todas as folhas nulas (preta) */
    long  qtd;
} RN;

RN   *rn_criar(void);
void  rn_liberar(RN *t);

int   rn_inserir(RN *t, int chave);        /* 1 = inseriu, 0 = já existia  */
int   rn_buscar(const RN *t, int chave);   /* 1 = achou,   0 = não achou   */
int   rn_remover(RN *t, int chave);        /* 1 = removeu, 0 = não existia */

long  rn_listarOrdenado(const RN *t, int *saida);
int   rn_altura(const RN *t);

int   rn_verificar(const RN *t);   /* 1 se valem ABB + as 5 propriedades (-t) */

#endif
