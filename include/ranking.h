#ifndef RANKING_H
#define RANKING_H

#include "types.h"

/* ── Calcule le score d'une query (fréquence + récence) ── */
double compute_score(const Query *q);

/* ── Sélectionne et affiche les k meilleures suggestions ── *
 *   Utilise un min-heap → O(n log k) au lieu de O(n²)      */
void top_k(Query arr[], int n, int k);

/* ── Variante silencieuse : remplit result[k] sans printf ── */
int top_k_silent(Query arr[], int n, int k, Query *result);

#endif /* RANKING_H */
