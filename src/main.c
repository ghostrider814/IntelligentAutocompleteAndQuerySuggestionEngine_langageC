#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../include/trie.h"
#include "../include/dataset.h"
#include "../include/benchmark.h"

/* ══════════════════════════════════════════════════
   Portabilité clavier : raw mode Linux / conio Windows
   ══════════════════════════════════════════════════ */

#ifdef _WIN32
  #include <conio.h>
  #define CLEAR_CMD "cls"

  static void term_init(void)  { /* rien */ }
  static void term_reset(void) { /* rien */ }
  static int  get_char(void)   { return _getch(); }

#else
  #include <termios.h>
  #include <unistd.h>
  #define CLEAR_CMD "clear"

  static struct termios orig_term;

  static void term_init(void)
  {
      struct termios raw;
      tcgetattr(STDIN_FILENO, &orig_term);
      raw = orig_term;
      raw.c_lflag &= (tcflag_t)~(ECHO | ICANON);
      tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw);
  }

  static void term_reset(void)
  {
      tcsetattr(STDIN_FILENO, TCSAFLUSH, &orig_term);
  }

  static int get_char(void) { return getchar(); }
#endif

/* ══════════════════════════════════════════════════
   Affichage principal
   ══════════════════════════════════════════════════ */

static void render(const char *input, TrieNode *root)
{
    system(CLEAR_CMD);

    printf("╔══════════════════════════════════════════════╗\n");
    printf("║         AUTOCOMPLETE ENGINE                  ║\n");
    printf("║  ESC=quitter  ENTER=effacer  TAB=benchmark   ║\n");
    printf("╚══════════════════════════════════════════════╝\n\n");

    printf("  Saisie : %s█\n", input);

    if (input[0] != '\0')
        autocomplete(root, input);
    else
        printf("\n  (commencez à taper...)\n");
}

/* ══════════════════════════════════════════════════
   Mode benchmark interactif (TAB)
   ══════════════════════════════════════════════════ */

static void run_benchmarks(TrieNode *root, const char *prefix)
{
    term_reset();          /* rétablir le mode normal pour printf */
    system(CLEAR_CMD);

    benchmark_full(root, prefix[0] ? prefix : "the", 1000);

    printf("\n  Appuyez sur ENTER pour revenir...\n");
    getchar();

    term_init();           /* remettre en raw mode */
}

/* ══════════════════════════════════════════════════
   main
   ══════════════════════════════════════════════════ */

int main(void)
{
    /* ── Chargement du dataset ── */
    TrieNode *root = create_node();

    int loaded = load_dataset(root, "data/queries.txt");
    if (loaded <= 0) {
        fprintf(stderr, "Aucune donnée chargée. Arrêt.\n");
        free_trie(root);
        return EXIT_FAILURE;
    }

    /* ── Mode raw (lecture caractère par caractère) ── */
    term_init();

    /* Assure la restauration du terminal même en cas de Ctrl+C */
    atexit(term_reset);

    /* ── Boucle principale ── */
    char input[MAX_WORD] = "";
    int  pos             = 0;

    render(input, root);

    while (1) {
        int c = get_char();

        switch (c) {
            /* ESC → quitter */
            case 27:
                goto quit;

            /* TAB → benchmark avec le préfixe actuel */
            case '\t':
                run_benchmarks(root, input);
                render(input, root);
                break;

            /* ENTER → vider la saisie */
            case '\r':
            case '\n':
                input[0] = '\0';
                pos = 0;
                render(input, root);
                break;

            /* Backspace (127 Linux, 8 Windows) */
            case 127:
            case 8:
                if (pos > 0) {
                    input[--pos] = '\0';
                    render(input, root);
                }
                break;

            /* Caractère normal */
            default:
                if (c >= 32 && c < ALPHABET && pos < MAX_WORD - 1) {
                    input[pos++] = (char)c;
                    input[pos]   = '\0';
                    render(input, root);
                }
                break;
        }
    }

quit:
    free_trie(root);
    return EXIT_SUCCESS;
}
