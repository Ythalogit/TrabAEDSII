#include <stdio.h>
#include <stdlib.h>

#include "arvore_bp.h"

/* Cria um nó vazio. calloc já zera n, prox e os vetores. */
static TNoBP *cria_no(int eh_folha) {
    TNoBP *no = (TNoBP *) calloc(1, sizeof(TNoBP));
    if (no == NULL) {
        fprintf(stderr, "Memoria insuficiente para a arvore B+.\n");
        exit(1);
    }
    no->eh_folha = eh_folha;
    return no;
}

/* Inserção recursiva. Devolve 1 se o nó foi dividido; nesse caso, *sobe recebe a chave que deve ser
inserida no pai e *novo recebe o novo nó (irmão à direita). Devolve 0 se não houve divisão. */
static int inserir_rec(TNoBP *no, int chave, int rrn, int *sobe, TNoBP **novo) {
    int i;

    if (no->eh_folha) {
        for (i = 0; i < no->n; i++)
            if (no->chaves[i] == chave)
                return 0;                       /* chave repetida: ignora */

        /* insere de forma ordenada na folha */
        i = no->n - 1;
        while (i >= 0 && no->chaves[i] > chave) {
            no->chaves[i + 1] = no->chaves[i];
            no->rrn[i + 1] = no->rrn[i];
            i--;
        }
        no->chaves[i + 1] = chave;
        no->rrn[i + 1] = rrn;
        no->n++;

        if (no->n <= BP_MAX_CHAVES)
            return 0;                           /* coube: nada a dividir */

        /* a folha estourou: a metade direita vai para uma folha nova */
        int meio = no->n / 2;
        TNoBP *dir = cria_no(1);
        for (i = meio; i < no->n; i++) {
            dir->chaves[dir->n] = no->chaves[i];
            dir->rrn[dir->n] = no->rrn[i];
            dir->n++;
        }
        no->n = meio;
        dir->prox = no->prox;                   /* mantém o encadeamento das folhas */
        no->prox = dir;
        *sobe = dir->chaves[0];                 /* B+: a chave é COPIADA para o pai e continua na folha */
        *novo = dir;
        return 1;
    }

    /* nó interno: escolhe o filho por onde descer */
    i = 0;
    while (i < no->n && chave >= no->chaves[i])
        i++;

    int sobe_filho;
    TNoBP *novo_filho;
    if (!inserir_rec(no->filhos[i], chave, rrn, &sobe_filho, &novo_filho))
        return 0;

    /* o filho se dividiu: encaixa o separador e o novo filho na posição i deste nó */
    for (int j = no->n; j > i; j--) {
        no->chaves[j] = no->chaves[j - 1];
        no->filhos[j + 1] = no->filhos[j];
    }
    no->chaves[i] = sobe_filho;
    no->filhos[i + 1] = novo_filho;
    no->n++;

    if (no->n <= BP_MAX_CHAVES)
        return 0;

    /* o nó interno estourou: a chave do meio SOBE (não fica em nenhum dos dois nós) */
    int meio = no->n / 2;
    TNoBP *dir = cria_no(0);
    *sobe = no->chaves[meio];
    for (i = meio + 1; i < no->n; i++) {
        dir->chaves[dir->n] = no->chaves[i];
        dir->filhos[dir->n] = no->filhos[i];
        dir->n++;
    }
    dir->filhos[dir->n] = no->filhos[no->n];
    no->n = meio;
    *novo = dir;
    return 1;
}

void bp_inserir(TNoBP **raiz, int chave, int rrn) {
    int sobe;
    TNoBP *novo;

    if (*raiz == NULL) {                        /* árvore vazia: a raiz é uma folha */
        *raiz = cria_no(1);
        (*raiz)->chaves[0] = chave;
        (*raiz)->rrn[0] = rrn;
        (*raiz)->n = 1;
        return;
    }
    if (inserir_rec(*raiz, chave, rrn, &sobe, &novo)) {
        /* a raiz se dividiu: a árvore cresce um nível */
        TNoBP *nova_raiz = cria_no(0);
        nova_raiz->chaves[0] = sobe;
        nova_raiz->filhos[0] = *raiz;
        nova_raiz->filhos[1] = novo;
        nova_raiz->n = 1;
        *raiz = nova_raiz;
    }
}

int bp_buscar(TNoBP *raiz, int chave) {
    TNoBP *no = raiz;
    if (no == NULL)
        return -1;
    while (!no->eh_folha) {                     /* desce até uma folha */
        int i = 0;
        while (i < no->n && chave >= no->chaves[i])
            i++;
        no = no->filhos[i];
    }
    for (int i = 0; i < no->n; i++)
        if (no->chaves[i] == chave)
            return no->rrn[i];
    return -1;
}

void bp_imprime(TNoBP *no, int nivel) {
    if (no == NULL)
        return;
    for (int i = 0; i < nivel; i++)
        printf("\t");
    printf(no->eh_folha ? "[folha] " : "[no] ");
    for (int i = 0; i < no->n; i++)
        printf(i == 0 ? "%d" : " | %d", no->chaves[i]);
    printf("\n");
    if (!no->eh_folha)
        for (int i = 0; i <= no->n; i++)
            bp_imprime(no->filhos[i], nivel + 1);
}

void bp_imprime_folhas(TNoBP *raiz) {
    TNoBP *no = raiz;
    if (no == NULL)
        return;
    while (!no->eh_folha)
        no = no->filhos[0];
    printf("Folhas encadeadas: ");
    while (no != NULL) {
        printf("[");
        for (int i = 0; i < no->n; i++)
            printf(i == 0 ? "%d" : " %d", no->chaves[i]);
        printf("]%s", no->prox != NULL ? " -> " : "");
        no = no->prox;
    }
    printf("\n");
}

void bp_libera(TNoBP *no) {
    if (no == NULL)
        return;
    if (!no->eh_folha)
        for (int i = 0; i <= no->n; i++)
            bp_libera(no->filhos[i]);
    free(no);
}

void criar_arvore_bp(FILE *arq, int nFunc) {
    TNoBP *raiz = NULL;

    /* lê os registros na ordem em que estão no arquivo: a chave é o código e o valor é o RRN */
    for (int i = 0; i < nFunc; i++) {
        if (fseek(arq, (long) i * tamanho_registro(), SEEK_SET) != 0)
            break;
        TFunc *f = le_funcionario(arq);
        if (f == NULL)
            break;
        bp_inserir(&raiz, f->cod, i);
        free(f);
    }

    printf("\nArvore B+ (no maximo %d chaves por no)\n", BP_MAX_CHAVES);
    bp_imprime(raiz, 0);
    printf("\n");
    bp_imprime_folhas(raiz);

    int chave = -1;
    printf("\nInforme o codigo do funcionario a buscar na arvore B+ (digite -1 para nao buscar): ");
    if (scanf("%d", &chave) == 1 && chave != -1) {
        int rrn = bp_buscar(raiz, chave);
        if (rrn >= 0 && fseek(arq, (long) rrn * tamanho_registro(), SEEK_SET) == 0) {
            TFunc *f = le_funcionario(arq);
            if (f != NULL) {
                printf("Codigo %d encontrado na arvore B+ (RRN %d):\n", chave, rrn);
                imprime_funcionario(f);
                free(f);
            }
        } else {
            printf("Funcionario com codigo %d nao encontrado na arvore B+.\n", chave);
        }
    }
    bp_libera(raiz);
}