#ifndef TYPES_H
#define TYPES_H

/* ── Taille de l'alphabet (ASCII imprimable) ── */
#define ALPHABET    128

/* ── Longueur max d'un mot / query ── */
#define MAX_WORD    100

/* ── Nombre de suggestions retournées ── */
#define TOP_K       5

/* ── Taille max du buffer collect() ── */
#define MAX_COLLECT 2000

/* ── Distance Levenshtein max pour le fuzzy match ── */
#define FUZZY_MAX_DIST 2

/* ─────────────────────────────────────────────────
   Query : unité de base stockée dans le trie
   ───────────────────────────────────────────────── */
typedef struct {
    char   text[MAX_WORD]; /* mot complet              */
    int    frequency;      /* nb d'occurrences         */
    long   last_used;      /* timestamp dernière utili */
    double score;          /* score calculé (ranking)  */
} Query;

#endif /* TYPES_H */
