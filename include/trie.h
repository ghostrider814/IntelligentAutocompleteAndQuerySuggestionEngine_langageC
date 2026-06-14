#ifndef TRIE_H
#define TRIE_H

#include "types.h"

/* ─────────────────────────────────────────────────
   TrieNode : nœud du trie
   Chaque nœud contient 128 pointeurs enfants (ASCII)
   ───────────────────────────────────────────────── */
typedef struct TrieNode {
    struct TrieNode *children[ALPHABET];
    int   is_end;   /* 1 si ce nœud termine un mot  */
    Query query;    /* données du mot (si is_end==1) */
} TrieNode;

/* ── Création / destruction ── */
TrieNode *create_node(void);
void      free_trie(TrieNode *root);

/* ── Insertion / recherche ── */
void      insert(TrieNode *root, const char *word, int freq);
TrieNode *search_prefix(TrieNode *root, const char *prefix);

/* ── Collecte et autocomplétion ── */
void      collect(TrieNode *node, Query *arr, int *n, int limit);
int       autocomplete_count(TrieNode *root, const char *prefix);
void      autocomplete(TrieNode *root, const char *prefix);

/* ── GUI : retourne les k meilleures suggestions dans results[] ──────── *
 *   *is_fuzzy est mis à 1 si le résultat vient du fuzzy matching         *
 *   Retourne le nombre de suggestions trouvées (0 si aucune)             */
int       get_suggestions(TrieNode *root, const char *prefix,
                          Query *results, int k, int *is_fuzzy);

#endif /* TRIE_H */