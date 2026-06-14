#ifndef LEVENSHTEIN_H
#define LEVENSHTEIN_H

/* ── Distance d'édition entre deux chaînes ──────────── *
 *   Allocation dynamique (pas de VLA) → pas de stack    *
 *   overflow sur les longues chaînes                    *
 *   Retourne -1 en cas d'erreur d'allocation            */
int levenshtein(const char *a, const char *b);

/* ── Helper : minimum de trois entiers ── */
int min3(int a, int b, int c);

#endif /* LEVENSHTEIN_H */
