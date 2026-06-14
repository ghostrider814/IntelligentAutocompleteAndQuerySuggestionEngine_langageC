#include <stdio.h>
#include <string.h>
#include <time.h>

#include "../include/ranking.h"

/* ══════════════════════════════════════════════════
   Score : pondération fréquence + récence
   score = 0.7 * freq + 100 / secondes_depuis_usage
   ══════════════════════════════════════════════════ */

double compute_score(const Query *q)
{
    long now = (long)time(NULL);
    long rec = now - q->last_used;
    if (rec < 1) rec = 1;

    return (0.7 * q->frequency) + (100.0 / rec);
}

/* ══════════════════════════════════════════════════
   Min-heap (scores les plus faibles en tête)
   On garde les k meilleurs scores dans le heap.
   Complexité : O(n log k) vs O(n²) du bubble sort
   ══════════════════════════════════════════════════ */

static void heap_swap(Query *a, Query *b)
{
    Query tmp = *a;
    *a = *b;
    *b = tmp;
}

/* Remonte l'élément à l'indice i vers la racine */
static void heap_push(Query *heap, int *size, Query q)
{
    heap[*size] = q;
    int i = (*size)++;

    while (i > 0) {
        int parent = (i - 1) / 2;
        if (heap[parent].score <= heap[i].score) break;
        heap_swap(&heap[parent], &heap[i]);
        i = parent;
    }
}

/* Supprime la racine (score minimum) et réorganise */
static void heap_pop(Query *heap, int *size)
{
    if (*size == 0) return;
    heap[0] = heap[--(*size)];

    int i = 0;
    while (1) {
        int l = 2 * i + 1;
        int r = 2 * i + 2;
        int smallest = i;

        if (l < *size && heap[l].score < heap[smallest].score)
            smallest = l;
        if (r < *size && heap[r].score < heap[smallest].score)
            smallest = r;
        if (smallest == i) break;

        heap_swap(&heap[i], &heap[smallest]);
        i = smallest;
    }
}

/* ══════════════════════════════════════════════════
   top_k_silent : sélectionne les k meilleurs sans
   rien afficher. Remplit result[0..retval-1].
   ══════════════════════════════════════════════════ */

int top_k_silent(Query arr[], int n, int k, Query *result)
{
    if (n == 0 || k == 0) return 0;

    /* Calculer les scores */
    for (int i = 0; i < n; i++)
        arr[i].score = compute_score(&arr[i]);

    /* Min-heap de taille k */
    Query heap[TOP_K + 1];
    int   heap_size = 0;

    for (int i = 0; i < n; i++) {
        if (heap_size < k) {
            heap_push(heap, &heap_size, arr[i]);
        } else if (arr[i].score > heap[0].score) {
            heap_pop(heap, &heap_size);
            heap_push(heap, &heap_size, arr[i]);
        }
    }

    /* Extraire du min-heap → ordre croissant → inverser */
    int result_n = heap_size;
    for (int i = heap_size - 1; i >= 0; i--) {
        result[i] = heap[0];
        heap_pop(heap, &heap_size);
    }

    return result_n;
}

/* ══════════════════════════════════════════════════
   top_k : version publique avec affichage
   ══════════════════════════════════════════════════ */

void top_k(Query arr[], int n, int k)
{
    Query result[TOP_K];
    int   result_n = top_k_silent(arr, n, k, result);

    printf("\n  ┌─ Suggestions (%d) ───────────────────────┐\n", result_n);
    for (int i = 0; i < result_n; i++) {
        printf("  │ %d. %-30s score: %6.2f │\n",
               i + 1, result[i].text, result[i].score);
    }
    printf("  └──────────────────────────────────────────┘\n");
}
