#include <stdlib.h>
#include <string.h>

#include "../include/levenshtein.h"

/* ── Minimum de trois entiers ── */
int min3(int a, int b, int c)
{
    int m = a < b ? a : b;
    return m < c ? m : c;
}

/* ══════════════════════════════════════════════════
   Distance de Levenshtein (programmation dynamique)

   AVANT : int dp[n+1][m+1]  → VLA, stack overflow
           sur les longues chaînes

   APRÈS : malloc → heap, taille quelconque,
           libération explicite
   ══════════════════════════════════════════════════ */

int levenshtein(const char *a, const char *b)
{
    if (!a || !b) return -1;

    int n = (int)strlen(a);
    int m = (int)strlen(b);

    /* Allocation dynamique sur le heap */
    int *dp = malloc((size_t)(n + 1) * (size_t)(m + 1) * sizeof(int));
    if (!dp) return -1;

    /* Macro d'accès 2D sur tableau 1D */
#define DP(i, j) dp[(i) * (m + 1) + (j)]

    /* Cas de base */
    for (int i = 0; i <= n; i++) DP(i, 0) = i;
    for (int j = 0; j <= m; j++) DP(0, j) = j;

    /* Remplissage */
    for (int i = 1; i <= n; i++) {
        for (int j = 1; j <= m; j++) {
            if (a[i-1] == b[j-1])
                DP(i, j) = DP(i-1, j-1);
            else
                DP(i, j) = 1 + min3(DP(i-1, j),
                                    DP(i, j-1),
                                    DP(i-1, j-1));
        }
    }

    int result = DP(n, m);

    free(dp);
#undef DP

    return result;
}
