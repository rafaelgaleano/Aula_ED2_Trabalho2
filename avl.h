/* avl.h — árvore AVL.
 * Convenções (as mesmas da Lista 4):
 *   - altura em ARESTAS: folha tem altura 0; árvore vazia tem altura -1;
 *   - FB(p) = hD - hE; a árvore é AVL quando todo nó tem FB em {-1, 0, +1};
 *   - chaves repetidas não são inseridas;
 *   - na remoção de nó com dois filhos usa-se o SUCESSOR.
 * Estruturas de Dados II (CMP2109) — PUC Goiás — Trabalho 2 */
#ifndef AVL_H
#define AVL_H

typedef struct NoAVL {
    int chave;
    int altura;
    struct NoAVL *esq, *dir;
} NoAVL;

typedef struct { NoAVL *raiz; long qtd; } AVL;

AVL  *avl_criar(void);
void  avl_liberar(AVL *a);

int   avl_inserir(AVL *a, int chave);       /* 1 = inseriu, 0 = já existia  */
int   avl_buscar(const AVL *a, int chave);  /* 1 = achou,   0 = não achou   */
int   avl_remover(AVL *a, int chave);       /* 1 = removeu, 0 = não existia */

long  avl_listarOrdenado(const AVL *a, int *saida);  /* percurso em ordem */
int   avl_altura(const AVL *a);

int   avl_verificar(const AVL *a);   /* 1 se é ABB e AVL válida (usado em -t) */

#endif
