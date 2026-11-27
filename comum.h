/* comum.h — contadores compartilhados pelas três estruturas do Trabalho 2.
 *
 * Estruturas de Dados II (CMP2109) — PUC Goiás — Trabalho 2 */
#ifndef COMUM_H
#define COMUM_H

/* ------------------------------------------------------------------ */
/* CONTADORES                                                          */
/* Cada estrutura soma nestes campos durante as operações. O programa  */
/* principal zera os contadores antes de cada fase (inserção, busca…)  */
/* e grava os valores no CSV ao final da fase.                         */
/*                                                                     */
/* comparacoes: quantas vezes a chave procurada foi comparada com a    */
/*              chave de um nó (árvores) ou de um elemento da lista do */
/*              balde (hash). Uma comparação "menor/igual/maior" com o */
/*              mesmo nó conta como UMA.                               */
/* rotacoes:    rotações feitas pelas árvores (dupla conta como 2).   */
/* colisoes:    inserções na hash que caíram num balde já ocupado.     */
/* movidas:     chaves reinseridas pela hash durante o rehashing.      */
/* ------------------------------------------------------------------ */
typedef struct {
    long long comparacoes;
    long long rotacoes;
    long long colisoes;
    long long movidas;
} Metricas;

extern Metricas met;          /* definida em benchmark.c */

#endif
