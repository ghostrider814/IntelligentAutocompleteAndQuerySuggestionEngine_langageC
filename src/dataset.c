#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include "../include/dataset.h"

/* ── Convertit un mot en minuscules (in-place) ── */
static void normalize(char *word)
{
    for (int i = 0; word[i]; i++)
        word[i] = (char)tolower((unsigned char)word[i]);
}

/* ══════════════════════════════════════════════════
   load_dataset

   AVANT : freq = position dans le fichier (incorrect)
           → chaque occurrence écrase la précédente

   APRÈS : chaque occurrence insère avec freq = 1
           → trie.insert additionne si le mot existe
           → résultat : fréquence réelle du mot
   ══════════════════════════════════════════════════ */

int load_dataset(TrieNode *root, const char *file)
{
    FILE *f = fopen(file, "r");
    if (!f) {
        fprintf(stderr, "[dataset] Impossible d'ouvrir '%s'\n", file);
        return -1;
    }

    char word[MAX_WORD];
    int  tokens   = 0;
    int  distinct = 0;

    while (fscanf(f, "%99s", word) == 1) {
        normalize(word);

        /* Vérifie si le mot existait déjà avant insertion */
        TrieNode *existing = search_prefix(root, word);
        int already_end = (existing && existing->is_end);

        insert(root, word, 1);

        if (!already_end) distinct++;
        tokens++;
    }

    fclose(f);

    printf("[dataset] %d tokens chargés (%d mots distincts) depuis '%s'\n",
           tokens, distinct, file);

    return tokens;
}
