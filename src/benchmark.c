#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "../include/benchmark.h"
#include "../include/trie.h"

/* ══════════════════════════════════════════════════
   Helpers portables pour la mesure de temps
   ══════════════════════════════════════════════════ */

#ifdef _WIN32
  #include <windows.h>
  /* Retourne le temps en millisecondes */
  static double now_ms(void)
  {
      LARGE_INTEGER freq, cnt;
      QueryPerformanceFrequency(&freq);
      QueryPerformanceCounter(&cnt);
      return (double)cnt.QuadPart * 1000.0 / (double)freq.QuadPart;
  }
#else
  /* Retourne le temps en millisecondes */
  static double now_ms(void)
  {
      struct timespec ts;
      clock_gettime(CLOCK_MONOTONIC, &ts);
      return ts.tv_sec * 1000.0 + ts.tv_nsec / 1e6;
  }
#endif

/* qsort comparateur pour double */
static int cmp_double(const void *a, const void *b)
{
    double da = *(const double *)a;
    double db = *(const double *)b;
    return (da > db) - (da < db);
}

/* Percentile d'un tableau trié */
static double percentile(double *sorted, int n, double p)
{
    int idx = (int)(p * (n - 1));
    if (idx < 0) idx = 0;
    if (idx >= n) idx = n - 1;
    return sorted[idx];
}

/* ══════════════════════════════════════════════════
   benchmark_throughput
   Mesure le nombre de requêtes/seconde
   ══════════════════════════════════════════════════ */

void benchmark_throughput(TrieNode *root, const char *prefix, int iterations)
{
    /* On utilise autocomplete_count pour éviter
       le bruit de printf dans la mesure            */
    double t0 = now_ms();

    for (int i = 0; i < iterations; i++)
        autocomplete_count(root, prefix);

    double elapsed = now_ms() - t0;
    double sec     = elapsed / 1000.0;

    printf("\n  ┌─ Throughput ─────────────────────────────┐\n");
    printf("  │ Requêtes    : %-28d │\n", iterations);
    printf("  │ Temps total : %-25.4f ms  │\n", elapsed);
    printf("  │ Req/sec     : %-28.2f │\n", iterations / sec);
    printf("  └──────────────────────────────────────────┘\n");
}

/* ══════════════════════════════════════════════════
   benchmark_latency
   Mesure la latence par requête et affiche :
   min / mean / p50 / p95 / p99 / max
   ══════════════════════════════════════════════════ */

void benchmark_latency(TrieNode *root, const char *prefix, int iterations)
{
    double *latencies = malloc((size_t)iterations * sizeof(double));
    if (!latencies) {
        fprintf(stderr, "[benchmark] malloc failed\n");
        return;
    }

    for (int i = 0; i < iterations; i++) {
        double t0 = now_ms();
        autocomplete_count(root, prefix);
        latencies[i] = now_ms() - t0;
    }

    /* Tri pour les percentiles */
    qsort(latencies, (size_t)iterations, sizeof(double), cmp_double);

    double sum = 0.0;
    for (int i = 0; i < iterations; i++) sum += latencies[i];
    double mean = sum / iterations;

    printf("\n  ┌─ Latence (ms) ───────────────────────────┐\n");
    printf("  │ Min   : %-33.4f │\n", latencies[0]);
    printf("  │ Mean  : %-33.4f │\n", mean);
    printf("  │ p50   : %-33.4f │\n", percentile(latencies, iterations, 0.50));
    printf("  │ p95   : %-33.4f │\n", percentile(latencies, iterations, 0.95));
    printf("  │ p99   : %-33.4f │\n", percentile(latencies, iterations, 0.99));
    printf("  │ Max   : %-33.4f │\n", latencies[iterations - 1]);
    printf("  └──────────────────────────────────────────┘\n");

    free(latencies);
}

/* ══════════════════════════════════════════════════
   benchmark_memory
   Parcourt le trie en DFS itératif et compte les
   nœuds pour estimer la consommation mémoire.
   (pas d'appel récursif → pas de stack overflow)
   ══════════════════════════════════════════════════ */

void benchmark_memory(TrieNode *root)
{
    if (!root) {
        printf("[benchmark] Trie vide.\n");
        return;
    }

    /* Pile DFS sur le heap pour éviter la récursion */
    int       stack_cap  = 65536;
    TrieNode **stack     = malloc((size_t)stack_cap * sizeof(TrieNode *));
    if (!stack) {
        fprintf(stderr, "[benchmark] malloc failed\n");
        return;
    }

    long node_count  = 0;
    long word_count  = 0;
    int  top         = 0;

    stack[top++] = root;

    while (top > 0) {
        TrieNode *node = stack[--top];
        node_count++;
        if (node->is_end) word_count++;

        for (int i = 0; i < ALPHABET; i++) {
            if (node->children[i]) {
                if (top >= stack_cap) {
                    /* Agrandir la pile si nécessaire */
                    stack_cap *= 2;
                    TrieNode **tmp = realloc(stack,
                        (size_t)stack_cap * sizeof(TrieNode *));
                    if (!tmp) { free(stack); return; }
                    stack = tmp;
                }
                stack[top++] = node->children[i];
            }
        }
    }

    free(stack);

    long bytes = node_count * (long)sizeof(TrieNode);

    printf("\n  ┌─ Mémoire ────────────────────────────────┐\n");
    printf("  │ Nœuds      : %-28ld │\n", node_count);
    printf("  │ Mots       : %-28ld │\n", word_count);
    printf("  │ Taille/nœud: %-25lu bytes  │\n", (unsigned long)sizeof(TrieNode));
    printf("  │ Total      : %-22.2f KB      │\n", bytes / 1024.0);
    printf("  │            : %-22.2f MB      │\n", bytes / (1024.0 * 1024.0));
    printf("  └──────────────────────────────────────────┘\n");
}

/* ══════════════════════════════════════════════════
   benchmark_full : rapport complet
   ══════════════════════════════════════════════════ */

void benchmark_full(TrieNode *root, const char *prefix, int iterations)
{
    printf("\n╔══════════════════════════════════════════════╗\n");
    printf("║         BENCHMARK — préfixe: %-14s ║\n", prefix);
    printf("╚══════════════════════════════════════════════╝\n");

    benchmark_memory(root);
    benchmark_throughput(root, prefix, iterations);
    benchmark_latency(root, prefix, iterations);

    printf("\n[benchmark] Terminé.\n");
}