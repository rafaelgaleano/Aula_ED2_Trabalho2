/* benchmark.c — mede Hash, AVL e Rubro-Negra e grava os resultados em CSV.
 *
 * Para cada estrutura, cenário de entrada e tamanho N, executa as fases:
 *   insercao          insere N chaves distintas
 *   busca_sucesso     busca as N chaves (todas existem), em ordem aleatória
 *   busca_falha       busca N chaves que NÃO existem, em ordem aleatória
 *   percurso_ordenado lista todas as chaves em ordem crescente
 *   remocao           remove N/2 chaves, em ordem aleatória
 *
 * As chaves são inteiros distintos, espalhados pelo intervalo de int
 * (veja a função chave). Os dois cenários usam as MESMAS chaves; muda
 * só a ORDEM em que elas são inseridas:
 *   aleatorio   ordem embaralhada
 *   ordenado    ordem crescente
 * As buscas e remoções são sempre em ordem aleatória.
 *
 * Cada fase é repetida R vezes e o CSV guarda a MEDIANA dos tempos.
 * Comparações, rotações etc. são determinísticas (mesma semente, mesmos
 * dados), então vêm da primeira repetição.
 *
 * Uso:  ./benchmark [opções]       (./benchmark -h para ajuda)
 *
 * Estruturas de Dados II (CMP2109) — PUC Goiás — Trabalho 2 */
#define _POSIX_C_SOURCE 199309L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "comum.h"
#include "hash.h"
#include "avl.h"
#include "rn.h"

Metricas met;

/* ================================================================== */
/* Cronômetro (milissegundos)                                          */
/* ================================================================== */
#ifdef _WIN32
#include <windows.h>
static double agoraMs(void) {
    static LARGE_INTEGER freq = {0};
    LARGE_INTEGER t;
    if (freq.QuadPart == 0) QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&t);
    return (double)t.QuadPart * 1000.0 / (double)freq.QuadPart;
}
#else
#include <time.h>
static double agoraMs(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000.0 + ts.tv_nsec / 1e6;
}
#endif

/* ================================================================== */
/* Gerador pseudoaleatório próprio (xorshift64*).                      */
/* Não usamos rand(): ele muda de um sistema para outro (no Windows,   */
/* RAND_MAX é só 32767). Assim, a mesma semente gera os mesmos dados   */
/* em qualquer computador.                                             */
/* ================================================================== */
static uint64_t estadoRng = 88172645463325252ULL;
static void semear(uint64_t s) { estadoRng = s ? s : 88172645463325252ULL; }
static uint64_t aleatorio64(void) {
    estadoRng ^= estadoRng >> 12;
    estadoRng ^= estadoRng << 25;
    estadoRng ^= estadoRng >> 27;
    return estadoRng * 2685821657736338717ULL;
}
/* Embaralhamento de Fisher–Yates, O(n). */
static void embaralhar(int *v, long n) {
    for (long i = n - 1; i > 0; i--) {
        long j = (long)(aleatorio64() % (uint64_t)(i + 1));
        int t = v[i]; v[i] = v[j]; v[j] = t;
    }
}

/* ================================================================== */
/* Configuração (pode ser alterada pela linha de comando)              */
/* ================================================================== */
static long        cfgMaxN     = 1000000;
static int         cfgReps     = 5;
static FuncaoHash  cfgFuncao   = HASH_DIVISAO;
static double      cfgAlfaMax  = 0.75;
static int         cfgMInicial = 1009;
static uint64_t    cfgSemente  = 2026;
static const char *cfgSaida    = "resultados.csv";

/* ================================================================== */
/* Interface comum: cada estrutura é acessada pelos mesmos ponteiros   */
/* de função, para que o mesmo laço de medição sirva para as três.     */
/* ================================================================== */
typedef struct {
    const char *nome;
    void *(*criar)(void);
    void  (*liberar)(void *);
    int   (*inserir)(void *, int);
    int   (*buscar)(void *, int);
    int   (*remover)(void *, int);
    long  (*listar)(void *, int *);
    int   (*altura)(void *);            /* NULL para a hash */
} Estrutura;

static void *hCriar(void)               { return hash_criar(cfgMInicial, cfgFuncao, cfgAlfaMax); }
static void  hLiberar(void *s)          { hash_liberar(s); }
static int   hInserir(void *s, int k)   { return hash_inserir(s, k); }
static int   hBuscar(void *s, int k)    { return hash_buscar(s, k); }
static int   hRemover(void *s, int k)   { return hash_remover(s, k); }
static long  hListar(void *s, int *v)   { return hash_listarOrdenado(s, v); }

static void *aCriar(void)               { return avl_criar(); }
static void  aLiberar(void *s)          { avl_liberar(s); }
static int   aInserir(void *s, int k)   { return avl_inserir(s, k); }
static int   aBuscar(void *s, int k)    { return avl_buscar(s, k); }
static int   aRemover(void *s, int k)   { return avl_remover(s, k); }
static long  aListar(void *s, int *v)   { return avl_listarOrdenado(s, v); }
static int   aAltura(void *s)           { return avl_altura(s); }

static void *rCriar(void)               { return rn_criar(); }
static void  rLiberar(void *s)          { rn_liberar(s); }
static int   rInserir(void *s, int k)   { return rn_inserir(s, k); }
static int   rBuscar(void *s, int k)    { return rn_buscar(s, k); }
static int   rRemover(void *s, int k)   { return rn_remover(s, k); }
static long  rListar(void *s, int *v)   { return rn_listarOrdenado(s, v); }
static int   rAltura(void *s)           { return rn_altura(s); }

static const Estrutura ESTRUTURAS[] = {
    { "hash",        hCriar, hLiberar, hInserir, hBuscar, hRemover, hListar, NULL    },
    { "avl",         aCriar, aLiberar, aInserir, aBuscar, aRemover, aListar, aAltura },
    { "rubro_negra", rCriar, rLiberar, rInserir, rBuscar, rRemover, rListar, rAltura },
};
#define NUM_ESTRUTURAS 3

static const char *CENARIOS[] = { "aleatorio", "ordenado" };
#define NUM_CENARIOS 2

enum { INSERCAO, BUSCA_SUCESSO, BUSCA_FALHA, PERCURSO, REMOCAO, NUM_FASES };
static const char *FASES[] = {
    "insercao", "busca_sucesso", "busca_falha", "percurso_ordenado", "remocao"
};

static const long TAMANHOS[] = {
    1000, 2000, 5000, 10000, 20000, 50000, 100000, 200000, 500000, 1000000
};
#define NUM_TAMANHOS (sizeof TAMANHOS / sizeof TAMANHOS[0])

/* ================================================================== */
/* Dados de uma combinação (cenário, N)                                */
/* ================================================================== */
typedef struct {
    long n;
    int *insercao;   /* ordem de inserção (depende do cenário) */
    int *busca;      /* chaves presentes, embaralhadas          */
    int *ausentes;   /* chaves ausentes (ímpares), embaralhadas */
    int *remocao;    /* N/2 chaves presentes, embaralhadas      */
    int *saida;      /* área para o percurso ordenado           */
} Dados;

/* Gera a i-ésima chave: uma permutação pseudoaleatória de [0, 2^31).
 * Cada passo (xor com constante, multiplicação por ímpar mod 2^31,
 * x ^= x >> s) é inversível, então chaves de índices diferentes são
 * SEMPRE diferentes — não há repetidas — e ficam espalhadas por todo
 * o intervalo de int, como chaves "reais" (matrículas, CPFs, IDs...).
 * Se usássemos 0, 1, 2, 3... a função k mod m espalharia as chaves com
 * perfeição e a hash nunca teria colisões, o que não é realista. */
static int chave(long i, uint64_t semente) {
    const uint32_t MASCARA = 0x7FFFFFFFu;
    uint32_t x = ((uint32_t)i ^ (uint32_t)(semente * 0x9E3779B9u)) & MASCARA;
    x = (x * 0x2C1B3C6Du) & MASCARA;  x ^= x >> 12;
    x = (x * 0x297A2D39u) & MASCARA;  x ^= x >> 15;
    x = (x * 0x5BD1E995u) & MASCARA;  x ^= x >> 13;
    return (int)x;
}

static int cmpInt(const void *a, const void *b) {
    int x = *(const int *)a, y = *(const int *)b;
    return (x > y) - (x < y);
}

static void gerarDados(Dados *d, long n, int cenario) {
    d->n = n;
    d->insercao = malloc(n * sizeof(int));
    d->busca    = malloc(n * sizeof(int));
    d->ausentes = malloc(n * sizeof(int));
    d->remocao  = malloc(n * sizeof(int));
    d->saida    = malloc(n * sizeof(int));
    for (long i = 0; i < n; i++) {
        int k = chave(2 * i, cfgSemente);    /* índices pares: presentes */
        d->insercao[i] = d->busca[i] = d->remocao[i] = k;
        d->ausentes[i] = chave(2 * i + 1, cfgSemente);   /* ímpares: ausentes */
    }
    if (cenario == 0) embaralhar(d->insercao, n);            /* aleatório */
    else qsort(d->insercao, n, sizeof(int), cmpInt);         /* crescente */
    embaralhar(d->busca, n);
    embaralhar(d->ausentes, n);
    embaralhar(d->remocao, n);
}

static void liberarDados(Dados *d) {
    free(d->insercao); free(d->busca); free(d->ausentes);
    free(d->remocao);  free(d->saida);
}

/* ================================================================== */
/* Medição                                                             */
/* ================================================================== */
typedef struct {
    double    tempo[NUM_FASES];          /* mediana (ms)               */
    long long comparacoes[NUM_FASES];
    long long rotacoes[NUM_FASES];
    long long colisoes[NUM_FASES];
    long long movidas[NUM_FASES];
    int       altura[NUM_FASES];         /* após a fase; -1 na hash    */
    double    fatorCarga[NUM_FASES];     /* só hash                    */
    int       maiorLista[NUM_FASES];     /* só hash                    */
    int       rehashes[NUM_FASES];       /* só hash (acumulado)        */
} Resultado;

static int cmpDouble(const void *a, const void *b) {
    double x = *(const double *)a, y = *(const double *)b;
    return (x > y) - (x < y);
}

static void erro(const char *estrutura, const char *msg) {
    fprintf(stderr, "\nERRO em %s: %s\n", estrutura, msg);
    exit(1);
}

/* Registra contadores e estado da estrutura ao fim de uma fase.
 * Só é chamado na 1ª repetição e FORA do intervalo cronometrado. */
static void registrar(Resultado *r, int fase, const Estrutura *e, void *s) {
    r->comparacoes[fase] = met.comparacoes;
    r->rotacoes[fase]    = met.rotacoes;
    r->colisoes[fase]    = met.colisoes;
    r->movidas[fase]     = met.movidas;
    r->altura[fase]      = e->altura ? e->altura(s) : -1;
    if (e->altura == NULL) {
        Hash *h = s;
        r->fatorCarga[fase] = hash_fatorCarga(h);
        r->maiorLista[fase] = hash_maiorLista(h);
        r->rehashes[fase]   = h->rehashes;
    } else {
        r->fatorCarga[fase] = -1;
        r->maiorLista[fase] = -1;
        r->rehashes[fase]   = -1;
    }
}

static void medir(const Estrutura *e, const Dados *d, Resultado *r) {
    long n = d->n, metade = n / 2;
    double *tempos = malloc((size_t)cfgReps * NUM_FASES * sizeof(double));

    for (int rep = 0; rep < cfgReps; rep++) {
        void *s = e->criar();
        long cont;
        double t0;

        /* ---- inserção ---- */
        memset(&met, 0, sizeof met);
        cont = 0;
        t0 = agoraMs();
        for (long i = 0; i < n; i++) cont += e->inserir(s, d->insercao[i]);
        tempos[rep * NUM_FASES + INSERCAO] = agoraMs() - t0;
        if (cont != n) erro(e->nome, "insercao nao inseriu todas as chaves");
        if (rep == 0) registrar(r, INSERCAO, e, s);

        /* ---- busca com sucesso ---- */
        memset(&met, 0, sizeof met);
        cont = 0;
        t0 = agoraMs();
        for (long i = 0; i < n; i++) cont += e->buscar(s, d->busca[i]);
        tempos[rep * NUM_FASES + BUSCA_SUCESSO] = agoraMs() - t0;
        if (cont != n) erro(e->nome, "busca nao encontrou chave existente");
        if (rep == 0) registrar(r, BUSCA_SUCESSO, e, s);

        /* ---- busca sem sucesso ---- */
        memset(&met, 0, sizeof met);
        cont = 0;
        t0 = agoraMs();
        for (long i = 0; i < n; i++) cont += e->buscar(s, d->ausentes[i]);
        tempos[rep * NUM_FASES + BUSCA_FALHA] = agoraMs() - t0;
        if (cont != 0) erro(e->nome, "busca encontrou chave inexistente");
        if (rep == 0) registrar(r, BUSCA_FALHA, e, s);

        /* ---- percurso ordenado ---- */
        memset(&met, 0, sizeof met);
        t0 = agoraMs();
        cont = e->listar(s, d->saida);
        tempos[rep * NUM_FASES + PERCURSO] = agoraMs() - t0;
        if (cont != n) erro(e->nome, "percurso nao listou todas as chaves");
        for (long i = 1; i < n; i++)
            if (d->saida[i - 1] >= d->saida[i]) erro(e->nome, "percurso fora de ordem");
        if (rep == 0) registrar(r, PERCURSO, e, s);

        /* ---- remoção de N/2 chaves ---- */
        memset(&met, 0, sizeof met);
        cont = 0;
        t0 = agoraMs();
        for (long i = 0; i < metade; i++) cont += e->remover(s, d->remocao[i]);
        tempos[rep * NUM_FASES + REMOCAO] = agoraMs() - t0;
        if (cont != metade) erro(e->nome, "remocao falhou");
        if (rep == 0) registrar(r, REMOCAO, e, s);

        e->liberar(s);
    }

    /* mediana de cada fase */
    double *v = malloc(cfgReps * sizeof(double));
    for (int f = 0; f < NUM_FASES; f++) {
        for (int rep = 0; rep < cfgReps; rep++) v[rep] = tempos[rep * NUM_FASES + f];
        qsort(v, cfgReps, sizeof(double), cmpDouble);
        r->tempo[f] = (cfgReps % 2) ? v[cfgReps / 2]
                                    : (v[cfgReps / 2 - 1] + v[cfgReps / 2]) / 2.0;
    }
    free(v);
    free(tempos);
}

/* ================================================================== */
/* Modo de teste (-t): confere as invariantes das árvores              */
/* ================================================================== */
static int testar(void) {
    const long n = 3000;
    Dados d;
    int ok = 1;
    for (int c = 0; c < NUM_CENARIOS; c++) {
        semear(cfgSemente);
        gerarDados(&d, n, c);
        AVL *a = avl_criar();
        RN  *t = rn_criar();
        for (long i = 0; i < n; i++) {
            avl_inserir(a, d.insercao[i]);
            rn_inserir(t, d.insercao[i]);
            if (i % 97 == 0 && (!avl_verificar(a) || !rn_verificar(t))) ok = 0;
        }
        if (!avl_verificar(a) || !rn_verificar(t)) ok = 0;
        for (long i = 0; i < n; i++) {           /* remove TODAS as chaves */
            if (!avl_remover(a, d.remocao[i]) || !rn_remover(t, d.remocao[i])) ok = 0;
            if (i % 97 == 0 && (!avl_verificar(a) || !rn_verificar(t))) ok = 0;
        }
        if (a->qtd != 0 || t->qtd != 0 || a->raiz != NULL || t->raiz != t->nil) ok = 0;
        avl_liberar(a);
        rn_liberar(t);
        liberarDados(&d);
        printf("Cenario %-10s: %s\n", CENARIOS[c], ok ? "AVL e RN corretas" : "FALHOU");
    }
    return ok ? 0 : 1;
}

/* ================================================================== */
/* Linha de comando                                                    */
/* ================================================================== */
static void ajuda(const char *prog) {
    printf("Uso: %s [opcoes]\n\n", prog);
    printf("  -n N       maior N a medir (padrao 1000000)\n");
    printf("  -r R       repeticoes por medicao; usa a mediana (padrao 5)\n");
    printf("  -f div|mult  funcao hash: divisao ou multiplicacao (padrao div)\n");
    printf("  -a ALFA    fator de carga maximo da hash; 0 = sem rehashing (padrao 0.75)\n");
    printf("  -m M       numero inicial de baldes da hash (padrao 1009)\n");
    printf("  -s SEM     semente dos dados aleatorios (padrao 2026)\n");
    printf("  -o ARQ     arquivo CSV de saida (padrao resultados.csv)\n");
    printf("  -t         so testa a corretude das arvores e sai\n");
    printf("  -h         mostra esta ajuda\n");
}

int main(int argc, char **argv) {
    int soTestar = 0;
    for (int i = 1; i < argc; i++) {
        const char *op = argv[i];
        const char *val = (i + 1 < argc) ? argv[i + 1] : NULL;
        if      (!strcmp(op, "-h")) { ajuda(argv[0]); return 0; }
        else if (!strcmp(op, "-t")) soTestar = 1;
        else if (!val) { fprintf(stderr, "Falta o valor de %s\n", op); return 1; }
        else if (!strcmp(op, "-n")) { cfgMaxN = atol(val); i++; }
        else if (!strcmp(op, "-r")) { cfgReps = atoi(val); i++; }
        else if (!strcmp(op, "-a")) { cfgAlfaMax = atof(val); i++; }
        else if (!strcmp(op, "-m")) { cfgMInicial = atoi(val); i++; }
        else if (!strcmp(op, "-s")) { cfgSemente = strtoull(val, NULL, 10); i++; }
        else if (!strcmp(op, "-o")) { cfgSaida = val; i++; }
        else if (!strcmp(op, "-f")) {
            if      (!strcmp(val, "div"))  cfgFuncao = HASH_DIVISAO;
            else if (!strcmp(val, "mult")) cfgFuncao = HASH_MULTIPLICACAO;
            else { fprintf(stderr, "Funcao hash invalida: %s\n", val); return 1; }
            i++;
        }
        else { fprintf(stderr, "Opcao desconhecida: %s (use -h)\n", op); return 1; }
    }
    if (soTestar) return testar();
    if (cfgReps < 1 || cfgMaxN < 1000 || cfgMInicial < 2) {
        fprintf(stderr, "Parametros invalidos (use -h)\n");
        return 1;
    }

    FILE *csv = fopen(cfgSaida, "w");
    if (!csv) { perror(cfgSaida); return 1; }

    /* 1ª linha: parâmetros usados (o script de gráficos lê e ignora '#') */
    fprintf(csv, "# funcao_hash=%s alfa_max=%.2f m_inicial=%d semente=%llu repeticoes=%d\n",
            cfgFuncao == HASH_DIVISAO ? "div" : "mult", cfgAlfaMax, cfgMInicial,
            (unsigned long long)cfgSemente, cfgReps);
    fprintf(csv, "estrutura,cenario,n,operacao,tempo_ms,comparacoes,rotacoes,"
                 "altura,colisoes,maior_lista,fator_carga,rehashes,movidas\n");

    printf("Parametros: hash=%s, alfa_max=%.2f%s, m_inicial=%d, semente=%llu, R=%d\n",
           cfgFuncao == HASH_DIVISAO ? "divisao" : "multiplicacao", cfgAlfaMax,
           cfgAlfaMax > 0 ? "" : " (sem rehashing)", cfgMInicial,
           (unsigned long long)cfgSemente, cfgReps);
    printf("Saida: %s\n\n", cfgSaida);

    double inicio = agoraMs();
    for (int c = 0; c < NUM_CENARIOS; c++) {
        for (size_t k = 0; k < NUM_TAMANHOS && TAMANHOS[k] <= cfgMaxN; k++) {
            long n = TAMANHOS[k];
            Dados d;
            semear(cfgSemente + (uint64_t)n);   /* mesmos dados p/ as 3 estruturas */
            gerarDados(&d, n, c);
            printf("[%-9s] N = %8ld :", CENARIOS[c], n);
            fflush(stdout);
            for (int e = 0; e < NUM_ESTRUTURAS; e++) {
                Resultado r;
                medir(&ESTRUTURAS[e], &d, &r);
                for (int f = 0; f < NUM_FASES; f++) {
                    fprintf(csv, "%s,%s,%ld,%s,%.4f,%lld,%lld,",
                            ESTRUTURAS[e].nome, CENARIOS[c], n, FASES[f], r.tempo[f],
                            r.comparacoes[f], r.rotacoes[f]);
                    if (r.altura[f] >= 0) fprintf(csv, "%d,", r.altura[f]);
                    else                  fprintf(csv, ",");
                    if (ESTRUTURAS[e].altura == NULL)
                        fprintf(csv, "%lld,%d,%.4f,%d,%lld\n", r.colisoes[f],
                                r.maiorLista[f], r.fatorCarga[f], r.rehashes[f], r.movidas[f]);
                    else
                        fprintf(csv, ",,,,\n");
                }
                printf("  %s ok", ESTRUTURAS[e].nome);
                fflush(stdout);
            }
            printf("\n");
            liberarDados(&d);
        }
    }
    fclose(csv);
    printf("\nConcluido em %.1f s. Agora rode:  python3 graficos.py %s\n",
           (agoraMs() - inicio) / 1000.0, cfgSaida);
    return 0;
}
