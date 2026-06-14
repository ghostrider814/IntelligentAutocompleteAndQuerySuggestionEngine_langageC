#ifndef DATASET_H
#define DATASET_H

#include "trie.h"

/* ── Charge un fichier texte dans le trie ──────────── *
 *   - Normalise les mots en minuscules                  *
 *   - Gère les doublons (incrémente la fréquence)       *
 *   Retourne le nombre de tokens lus, ou -1 si erreur  */
int load_dataset(TrieNode *root, const char *file);

#endif /* DATASET_H */
