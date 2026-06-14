/* ══════════════════════════════════════════════════
   main_gui.c — Interface graphique (raylib)
   Compile avec : make gui
   ══════════════════════════════════════════════════ */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include "C:/raylib/raylib/raylib-6.0_win64_mingw-w64/include/raylib.h"

#include "../include/trie.h"
#include "../include/dataset.h"
#include "../include/benchmark.h"

/* ── Dimensions de la fenêtre ── */
#define WIN_W        720
#define WIN_H        560
#define FPS          60

/* ── Layout ── */
#define PAD          24
#define TITLE_H      64
#define INPUT_H      56
#define SUGGEST_H    52
#define STATUS_H     36
#define SCORE_BAR_W  60

/* ── Typographie ── */
#define FONT_TITLE   28
#define FONT_INPUT   22
#define FONT_SUGGEST 19
#define FONT_SMALL   15

/* ══════════════════════════════════════════════════
   Palette de couleurs
   ══════════════════════════════════════════════════ */
static const Color C_BG         = { 15,  17,  26, 255 };  /* fond principal    */
static const Color C_PANEL      = { 25,  29,  48, 255 };  /* panneaux          */
static const Color C_INPUT_BG   = { 32,  37,  60, 255 };  /* champ de saisie   */
static const Color C_BORDER     = { 70,  80, 130, 255 };  /* bordures          */
static const Color C_ACCENT     = { 99, 155, 255, 255 };  /* accent bleu       */
static const Color C_ACCENT2    = { 60, 210, 180, 255 };  /* accent vert-cyan  */
static const Color C_TEXT       = {220, 225, 240, 255 };  /* texte principal   */
static const Color C_TEXT_DIM   = {120, 130, 160, 255 };  /* texte secondaire  */
static const Color C_SELECTED   = { 40,  60, 110, 255 };  /* suggestion select */
static const Color C_HOVER      = { 30,  40,  75, 255 };  /* survol            */
static const Color C_FUZZY      = {255, 180,  60, 255 };  /* indicateur fuzzy  */
static const Color C_SCORE_BG   = { 20,  24,  42, 255 };  /* fond barre score  */
static const Color C_SCORE_FG   = { 60, 160, 255, 255 };  /* barre score       */

/* ══════════════════════════════════════════════════
   État de l'interface
   ══════════════════════════════════════════════════ */
typedef struct {
    char  input[MAX_WORD];
    int   input_len;

    Query suggestions[TOP_K];
    int   suggestion_count;
    int   selected;       /* index sélectionné (-1 = aucun) */
    int   is_fuzzy;

    double max_score;     /* pour normaliser les barres      */

    /* Benchmark overlay */
    int   show_bench;
    char  bench_lines[8][64];
    int   bench_line_count;

    /* Curseur clignotant */
    float cursor_timer;
    int   cursor_visible;
} UIState;

/* ══════════════════════════════════════════════════
   Helpers de dessin
   ══════════════════════════════════════════════════ */

static void draw_rounded_rect(Rectangle r, float radius, Color fill, Color border)
{
    DrawRectangleRounded(r, radius, 8, fill);
    DrawRectangleRoundedLines(r, radius, 8, 1.5f, border);
}

static void draw_text_centered(const char *text, int x, int y, int w, int size, Color c)
{
    int tw = MeasureText(text, size);
    DrawText(text, x + (w - tw) / 2, y, size, c);
}

/* ══════════════════════════════════════════════════
   Mise à jour des suggestions
   ══════════════════════════════════════════════════ */

static void refresh_suggestions(TrieNode *root, UIState *ui)
{
    ui->suggestion_count = get_suggestions(
        root, ui->input,
        ui->suggestions, TOP_K,
        &ui->is_fuzzy
    );

    /* Calcule le score max pour les barres visuelles */
    ui->max_score = 0.01;
    for (int i = 0; i < ui->suggestion_count; i++)
        if (ui->suggestions[i].score > ui->max_score)
            ui->max_score = ui->suggestions[i].score;

    /* Réinitialise la sélection */
    ui->selected = (ui->suggestion_count > 0) ? 0 : -1;
}

/* ══════════════════════════════════════════════════
   Benchmark rapide vers buffer texte
   ══════════════════════════════════════════════════ */

static void run_bench_to_buffer(TrieNode *root,
                                const char *prefix,
                                UIState *ui)
{
    const int ITER = 500;
    ui->bench_line_count = 0;

    /* Throughput */
    double t0 = (double)GetTime();
    for (int i = 0; i < ITER; i++)
        autocomplete_count(root, prefix[0] ? prefix : "the");
    double elapsed = GetTime() - t0;

    snprintf(ui->bench_lines[ui->bench_line_count++], 64,
             "Préfixe   : \"%s\"", prefix[0] ? prefix : "the");
    snprintf(ui->bench_lines[ui->bench_line_count++], 64,
             "Itérations: %d", ITER);
    snprintf(ui->bench_lines[ui->bench_line_count++], 64,
             "Temps     : %.2f ms", elapsed * 1000.0);
    snprintf(ui->bench_lines[ui->bench_line_count++], 64,
             "Débit     : %.0f req/s", ITER / elapsed);

    /* Mémoire (comptage nœuds) */
    long node_count = 0;
    TrieNode *stack[65536];
    int top = 0;
    stack[top++] = root;
    while (top > 0) {
        TrieNode *n = stack[--top];
        node_count++;
        for (int i = 0; i < ALPHABET; i++)
            if (n->children[i] && top < 65535)
                stack[top++] = n->children[i];
    }
    long bytes = node_count * (long)sizeof(TrieNode);

    snprintf(ui->bench_lines[ui->bench_line_count++], 64,
             "Nœuds     : %ld", node_count);
    snprintf(ui->bench_lines[ui->bench_line_count++], 64,
             "Mémoire   : %.1f KB", bytes / 1024.0);
    snprintf(ui->bench_lines[ui->bench_line_count++], 64,
             "Suggestions: %d trouvée(s)", ui->suggestion_count);

    ui->show_bench = 1;
}

/* ══════════════════════════════════════════════════
   Dessin : titre
   ══════════════════════════════════════════════════ */

static void draw_title(void)
{
    Rectangle bar = { 0, 0, WIN_W, TITLE_H };
    DrawRectangleRec(bar, C_PANEL);
    DrawLineEx((Vector2){0, TITLE_H}, (Vector2){WIN_W, TITLE_H}, 1.5f, C_BORDER);

    DrawText("AUTOCOMPLETE", PAD, 12, FONT_TITLE, C_ACCENT);
    DrawText("ENGINE", PAD + MeasureText("AUTOCOMPLETE ", FONT_TITLE), 12,
             FONT_TITLE, C_ACCENT2);

    const char *hint = "TAB=bench  ESC=quitter  ↑↓=naviguer  ENTER=sélectionner";
    int hw = MeasureText(hint, FONT_SMALL);
    DrawText(hint, WIN_W - hw - PAD, TITLE_H - FONT_SMALL - 6,
             FONT_SMALL, C_TEXT_DIM);
}

/* ══════════════════════════════════════════════════
   Dessin : champ de saisie
   ══════════════════════════════════════════════════ */

static void draw_input(const UIState *ui)
{
    int y = TITLE_H + PAD;
    Rectangle box = { PAD, y, WIN_W - PAD * 2, INPUT_H };

    draw_rounded_rect(box, 0.3f, C_INPUT_BG, C_ACCENT);

    /* Icône loupe */
    DrawText("⌕", PAD + 12, y + (INPUT_H - FONT_INPUT) / 2, FONT_INPUT + 4, C_ACCENT);

    /* Texte saisi */
    int tx = PAD + 44;
    int ty = y + (INPUT_H - FONT_INPUT) / 2;

    if (ui->input_len == 0) {
        DrawText("Tapez votre recherche...", tx, ty, FONT_INPUT, C_TEXT_DIM);
    } else {
        DrawText(ui->input, tx, ty, FONT_INPUT, C_TEXT);
    }

    /* Curseur clignotant */
    if (ui->cursor_visible) {
        int cx = tx + MeasureText(ui->input, FONT_INPUT) + 2;
        DrawLine(cx, ty, cx, ty + FONT_INPUT, C_ACCENT);
    }
}

/* ══════════════════════════════════════════════════
   Dessin : liste de suggestions
   ══════════════════════════════════════════════════ */

static void draw_suggestions(const UIState *ui)
{
    int y0 = TITLE_H + PAD + INPUT_H + PAD;

    if (ui->input_len == 0) {
        draw_text_centered("Commencez à taper pour voir les suggestions",
                           0, y0 + 40, WIN_W, FONT_SMALL, C_TEXT_DIM);
        return;
    }

    if (ui->suggestion_count == 0) {
        draw_text_centered("Aucune suggestion trouvée",
                           0, y0 + 40, WIN_W, FONT_SUGGEST, C_TEXT_DIM);
        return;
    }

    /* Badge fuzzy */
    if (ui->is_fuzzy) {
        const char *fz = "~ correspondance approximative";
        int fw = MeasureText(fz, FONT_SMALL);
        Rectangle badge = { (WIN_W - fw) / 2.0f - 8, y0 - 2, fw + 16, 22 };
        DrawRectangleRounded(badge, 0.5f, 4, (Color){80, 50, 0, 200});
        DrawText(fz, (WIN_W - fw) / 2, y0 + 2, FONT_SMALL, C_FUZZY);
        y0 += 28;
    }

    for (int i = 0; i < ui->suggestion_count; i++) {
        Rectangle row = { PAD, y0 + i * (SUGGEST_H + 6),
                          WIN_W - PAD * 2, SUGGEST_H };

        /* Fond de la ligne */
        Color bg = (i == ui->selected) ? C_SELECTED : C_PANEL;
        DrawRectangleRounded(row, 0.25f, 6, bg);
        if (i == ui->selected)
            DrawRectangleRoundedLines(row, 0.25f, 6, 1.5f, C_ACCENT);

        /* Numéro */
        char num[4];
        snprintf(num, sizeof(num), "%d", i + 1);
        DrawText(num, (int)row.x + 14,
                 (int)row.y + (SUGGEST_H - FONT_SUGGEST) / 2,
                 FONT_SUGGEST, C_TEXT_DIM);

        /* Texte du mot */
        DrawText(ui->suggestions[i].text,
                 (int)row.x + 40,
                 (int)row.y + (SUGGEST_H - FONT_SUGGEST) / 2,
                 FONT_SUGGEST, C_TEXT);

        /* Métadonnées : fréquence */
        char meta[32];
        snprintf(meta, sizeof(meta), "×%d", ui->suggestions[i].frequency);
        int mw = MeasureText(meta, FONT_SMALL);
        DrawText(meta,
                 (int)(row.x + row.width) - SCORE_BAR_W - mw - 20,
                 (int)row.y + (SUGGEST_H - FONT_SMALL) / 2,
                 FONT_SMALL, C_TEXT_DIM);

        /* Barre de score */
        float ratio = (float)(ui->suggestions[i].score / ui->max_score);
        if (ratio > 1.f) ratio = 1.f;

        Rectangle score_bg = {
            row.x + row.width - SCORE_BAR_W - 8,
            row.y + (SUGGEST_H - 10) / 2.0f,
            SCORE_BAR_W, 10
        };
        Rectangle score_fg = { score_bg.x, score_bg.y,
                                score_bg.width * ratio, score_bg.height };

        DrawRectangleRounded(score_bg, 0.5f, 4, C_SCORE_BG);
        DrawRectangleRounded(score_fg, 0.5f, 4, C_SCORE_FG);
    }
}

/* ══════════════════════════════════════════════════
   Dessin : barre de statut
   ══════════════════════════════════════════════════ */

static void draw_status(const UIState *ui)
{
    int y = WIN_H - STATUS_H;
    DrawRectangle(0, y, WIN_W, STATUS_H, C_PANEL);
    DrawLineEx((Vector2){0, y}, (Vector2){WIN_W, y}, 1.0f, C_BORDER);

    char info[128];
    if (ui->input_len > 0)
        snprintf(info, sizeof(info),
                 "%d suggestion(s)  |  longueur: %d",
                 ui->suggestion_count, ui->input_len);
    else
        snprintf(info, sizeof(info), "Prêt");

    DrawText(info, PAD, y + (STATUS_H - FONT_SMALL) / 2,
             FONT_SMALL, C_TEXT_DIM);
}

/* ══════════════════════════════════════════════════
   Dessin : overlay benchmark
   ══════════════════════════════════════════════════ */

static void draw_bench_overlay(const UIState *ui)
{
    /* Fond semi-transparent */
    DrawRectangle(0, 0, WIN_W, WIN_H, (Color){0, 0, 0, 180});

    int panel_w = 380;
    int panel_h = 40 + ui->bench_line_count * 28 + 20;
    int px = (WIN_W - panel_w) / 2;
    int py = (WIN_H - panel_h) / 2;

    Rectangle panel = { px, py, panel_w, panel_h };
    draw_rounded_rect(panel, 0.08f, C_PANEL, C_ACCENT);

    DrawText("BENCHMARK", px + 16, py + 10, FONT_SUGGEST, C_ACCENT);

    for (int i = 0; i < ui->bench_line_count; i++) {
        DrawText(ui->bench_lines[i],
                 px + 16, py + 40 + i * 28,
                 FONT_SMALL, C_TEXT);
    }

    const char *close = "Appuyez sur une touche pour fermer";
    int cw = MeasureText(close, FONT_SMALL);
    DrawText(close, px + (panel_w - cw) / 2,
             py + panel_h - 20, FONT_SMALL, C_TEXT_DIM);
}

/* ══════════════════════════════════════════════════
   main
   ══════════════════════════════════════════════════ */

int main(void)
{
    /* ── Chargement dataset ── */
    TrieNode *root = create_node();
    int loaded = load_dataset(root, "data/queries.txt");
    if (loaded <= 0) {
        fprintf(stderr, "Aucune donnée chargée. Arrêt.\n");
        free_trie(root);
        return EXIT_FAILURE;
    }

    /* ── Init raylib ── */
    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_WINDOW_HIGHDPI);
    InitWindow(WIN_W, WIN_H, "Autocomplete Engine");
    SetTargetFPS(FPS);

    /* ── État UI ── */
    UIState ui = {0};
    ui.selected      = -1;
    ui.cursor_visible = 1;

    /* ── Boucle principale ── */
    while (!WindowShouldClose()) {

        /* ── Curseur clignotant ── */
        ui.cursor_timer += GetFrameTime();
        if (ui.cursor_timer >= 0.5f) {
            ui.cursor_timer   = 0;
            ui.cursor_visible = !ui.cursor_visible;
        }

        /* ── Fermeture overlay benchmark ── */
        if (ui.show_bench) {
            if (GetKeyPressed() != 0)
                ui.show_bench = 0;
            goto draw;
        }

        /* ── Touches spéciales ── */
        if (IsKeyPressed(KEY_ESCAPE)) break;

        if (IsKeyPressed(KEY_TAB)) {
            run_bench_to_buffer(root, ui.input, &ui);
            goto draw;
        }

        if (IsKeyPressed(KEY_ENTER) && ui.selected >= 0) {
            /* Valide la suggestion sélectionnée */
            strncpy(ui.input, ui.suggestions[ui.selected].text, MAX_WORD - 1);
            ui.input_len = (int)strlen(ui.input);
            refresh_suggestions(root, &ui);
        }

        if (IsKeyPressed(KEY_BACKSPACE) && ui.input_len > 0) {
            ui.input[--ui.input_len] = '\0';
            refresh_suggestions(root, &ui);
        }

        if (IsKeyPressed(KEY_UP) && ui.selected > 0)
            ui.selected--;

        if (IsKeyPressed(KEY_DOWN) && ui.selected < ui.suggestion_count - 1)
            ui.selected++;

        /* ── Saisie de caractères ── */
        int ch;
        while ((ch = GetCharPressed()) != 0) {
            if (ch >= 32 && ch < ALPHABET && ui.input_len < MAX_WORD - 1) {
                ui.input[ui.input_len++] = (char)ch;
                ui.input[ui.input_len]   = '\0';
                refresh_suggestions(root, &ui);
            }
        }

draw:
        /* ── Rendu ── */
        BeginDrawing();
        ClearBackground(C_BG);

        draw_title();
        draw_input(&ui);
        draw_suggestions(&ui);
        draw_status(&ui);

        if (ui.show_bench)
            draw_bench_overlay(&ui);

        EndDrawing();
    }

    CloseWindow();
    free_trie(root);
    return EXIT_SUCCESS;
}