#ifndef ARVORE_BP_H
#define ARVORE_BP_H

#include <stdio.h>
#include "funcionarios.h"

/* Máximo de chaves por nó. Para mudar a ordem da árvore, basta alterar este valor
(um nó interno tem no máximo BP_MAX_CHAVES + 1 filhos). */
#define BP_MAX_CHAVES 3

/* Nó da árvore B+. O mesmo tipo serve para folhas e nós internos.
- Nó interno: usa chaves[] como separadores e filhos[] como ponteiros para os filhos.
- Folha: usa chaves[] e rrn[] (posição do registro no arquivo de dados) e prox (próxima folha).
Os vetores têm uma posição a mais para guardar a chave que causa o estouro antes da divisão. */
typedef struct noBP {
    int eh_folha;
    int n;                               /* quantidade de chaves no nó */
    int chaves[BP_MAX_CHAVES + 1];
    int rrn[BP_MAX_CHAVES + 1];          /* só é usado nas folhas */
    struct noBP *filhos[BP_MAX_CHAVES + 2]; /* só é usado nos nós internos */
    struct noBP *prox;                   /* só é usado nas folhas: encadeamento em ordem */
} TNoBP;

/* Insere o par (chave, rrn) na árvore, dividindo nós quando necessário. Chave repetida é ignorada. */
void bp_inserir(TNoBP **raiz, int chave, int rrn);

/* Devolve o RRN associado à chave, ou -1 se a chave não existe. */
int bp_buscar(TNoBP *raiz, int chave);

/* Imprime a árvore em pré-ordem, com um TAB por nível para mostrar quem é filho de quem. */
void bp_imprime(TNoBP *no, int nivel);

/* Imprime as folhas na ordem do encadeamento (percurso sequencial). */
void bp_imprime_folhas(TNoBP *raiz);

/* Libera toda a árvore. */
void bp_libera(TNoBP *no);

/* Opção 12 do menu: lê os registros da base de dados, monta a árvore B+ (chave = código, valor = RRN),
imprime a árvore e permite buscar um funcionário pelo código. */
void criar_arvore_bp(FILE *arq, int nFunc);

#endif