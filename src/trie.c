#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "../include/trie.h"
#include "../include/ranking.h"
#include "../include/levenshtein.h"

/* ══════════════════════════════════════════════════
   Création / destruction
   ══════════════════════════════════════════════════ */

TrieNode *create_node(void)
{
    TrieNode *node = calloc(1, sizeof(TrieNode));
    if (!node) {
        fprintf(stderr, "[trie] malloc failed\n");
        exit(EXIT_FAILURE);
    }
    /* calloc met déjà tout à 0 / NULL */
    return node;
}

void free_trie(TrieNode *root)
{
    if (!root) return;
    for (int i = 0; i < ALPHABET; i++)
        free_trie(root->children[i]);
    free(root);
}

/* ══════════════════════════════════════════════════
   Insertion
   ══════════════════════════════════════════════════ */

void insert(TrieNode *root, const char *word, int freq)
{
    if (!root || !word) return;

    TrieNode *cur = root;

    for (int i = 0; word[i]; i++) {
        unsigned char c = (unsigned char)word[i];
        if (c >= ALPHABET) continue;   /* ignore non-ASCII */

        if (!cur->children[c])
            cur->children[c] = create_node();

        cur = cur->children[c];
    }

    if (cur->is_end) {
        /* Mot déjà présent → on additionne la fréquence  */
        cur->query.frequency += freq;
        cur->query.last_used  = time(NULL);
    } else {
        cur->is_end = 1;
        strncpy(cur->query.text, word, MAX_WORD - 1);
        cur->query.text[MAX_WORD - 1] = '\0';
        cur->query.frequency = freq;
        cur->query.last_used = time(NULL);
        cur->query.score     = 0.0;
    }
}

/* ══════════════════════════════════════════════════
   Recherche de préfixe
   ══════════════════════════════════════════════════ */

TrieNode *search_prefix(TrieNode *root, const char *prefix)
{
    if (!root || !prefix) return NULL;

    TrieNode *cur = root;

    for (int i = 0; prefix[i]; i++) {
        unsigned char c = (unsigned char)prefix[i];
        if (c >= ALPHABET) return NULL;
        if (!cur->children[c]) return NULL;
        cur = cur->children[c];
    }

    return cur;
}

/* ══════════════════════════════════════════════════
   Collecte récursive de tous les mots sous un nœud
   ══════════════════════════════════════════════════ */

void collect(TrieNode *node, Query *arr, int *n, int limit)
{
    if (!node || *n >= limit) return;

    if (node->is_end)
        arr[(*n)++] = node->query;

    for (int i = 0; i < ALPHABET && *n < limit; i++)
        collect(node->children[i], arr, n, limit);
}

/* ══════════════════════════════════════════════════
   Fuzzy fallback : collecte tous les mots dont le
   préfixe est à distance ≤ FUZZY_MAX_DIST du préfixe
   tapé par l'utilisateur
   ══════════════════════════════════════════════════ */

void fuzzy_collect(TrieNode *root,
                          const char *prefix,
                          int max_dist,
                          Query *arr, int *n, int limit)
{
    /* On ramasse d'abord tous les mots du trie */
    Query all[MAX_COLLECT];
    int   total = 0;
    collect(root, all, &total, MAX_COLLECT);

    int plen = (int)strlen(prefix);

    for (int i = 0; i < total && *n < limit; i++) {
        /* Comparer uniquement le préfixe du mot avec le préfixe tapé */
        char word_pfx[MAX_WORD];
        int  wlen = (int)strlen(all[i].text);
        int  cmp_len = plen < wlen ? plen : wlen;

        strncpy(word_pfx, all[i].text, cmp_len);
        word_pfx[cmp_len] = '\0';

        if (levenshtein(prefix, word_pfx) <= max_dist)
            arr[(*n)++] = all[i];
    }
}

/* ══════════════════════════════════════════════════
   autocomplete_count : compte les suggestions sans
   rien afficher (utile pour le benchmark)
   ══════════════════════════════════════════════════ */

int autocomplete_count(TrieNode *root, const char *prefix)
{
    TrieNode *node = search_prefix(root, prefix);
    if (!node) return 0;

    Query arr[MAX_COLLECT];
    int   n = 0;
    collect(node, arr, &n, MAX_COLLECT);
    return n;
}

/* ══════════════════════════════════════════════════
   autocomplete : point d'entrée principal
   1) Cherche le préfixe exact dans le trie
   2) Si 0 résultat → fuzzy match (Levenshtein)
   3) Classe et affiche les TOP_K meilleurs
   ══════════════════════════════════════════════════ */

void autocomplete(TrieNode *root, const char *prefix)
{
    if (!root || !prefix) return;

    /* Préfixe vide : pas de suggestion */
    if (prefix[0] == '\0') return;

    Query arr[MAX_COLLECT];
    int   n    = 0;
    int   fuzzy = 0;

    TrieNode *node = search_prefix(root, prefix);

    if (node) {
        collect(node, arr, &n, MAX_COLLECT);
    }

    if (n == 0) {
        /* Aucune correspondance exacte → fuzzy */
        fuzzy_collect(root, prefix, FUZZY_MAX_DIST, arr, &n, MAX_COLLECT);
        fuzzy = 1;
    }

    if (n == 0) {
        printf("  (aucune suggestion)\n");
        return;
    }

    if (fuzzy)
        printf("  [fuzzy match]\n");

    top_k(arr, n, TOP_K);
}

/* ══════════════════════════════════════════════════
   get_suggestions : version sans printf pour la GUI
   Remplit results[0..retval-1] avec les k meilleures
   suggestions. *is_fuzzy = 1 si fuzzy match utilisé.
   ══════════════════════════════════════════════════ */

int get_suggestions(TrieNode *root, const char *prefix,
                    Query *results, int k, int *is_fuzzy)
{
    if (!root || !prefix || prefix[0] == '\0') return 0;

    Query arr[MAX_COLLECT];
    int   n = 0;
    *is_fuzzy = 0;

    TrieNode *node = search_prefix(root, prefix);
    if (node)
        collect(node, arr, &n, MAX_COLLECT);

    if (n == 0) {
        fuzzy_collect(root, prefix, FUZZY_MAX_DIST, arr, &n, MAX_COLLECT);
        *is_fuzzy = 1;
    }

    if (n == 0) return 0;

    return top_k_silent(arr, n, k, results);
}