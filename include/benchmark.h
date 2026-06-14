#ifndef BENCHMARK_H
#define BENCHMARK_H

#include "trie.h"

/* ── Débit : requêtes par seconde ── */
void benchmark_throughput(TrieNode *root, const char *prefix, int iterations);

/* ── Latence par requête : min / mean / p50 / p95 / p99 / max ── */
void benchmark_latency(TrieNode *root, const char *prefix, int iterations);

/* ── Mémoire : nœuds alloués et taille estimée ── */
void benchmark_memory(TrieNode *root);

/* ── Rapport complet (appelle les 3 fonctions ci-dessus) ── */
void benchmark_full(TrieNode *root, const char *prefix, int iterations);

#endif /* BENCHMARK_H */
