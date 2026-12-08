#ifndef SAILOR_UI_H
#define SAILOR_UI_H

#include "raylib.h"
#include "astar.h"
#include <stdbool.h>

// Dark Obsidian / Deep Charcoal Starlight Palette (neutral dark, not blue-heavy)
#define COL_BG_TOP      ((Color){  9,  10,  13, 255 })
#define COL_BG_BOT      ((Color){ 16,  18,  22, 255 })
#define COL_PANEL       ((Color){ 23,  25,  31, 248 })
#define COL_PANEL_DARK  ((Color){ 14,  15,  19, 255 })
#define COL_PANEL_BD    ((Color){ 54,  58,  68, 255 })
#define COL_WATER       ((Color){ 28,  31,  38, 255 })
#define COL_WATER_LINE  ((Color){ 48,  53,  64, 255 })
#define COL_REEF        ((Color){ 64,  66,  72, 255 })
#define COL_REEF_HI     ((Color){112, 116, 126, 255 })
#define COL_STORM       ((Color){ 58,  26,  96, 255 })
#define COL_STORM_RING  ((Color){176, 148, 252, 255 })
#define COL_OPEN_BG     ((Color){ 72,  52,  16, 255 })
#define COL_OPEN_BD     ((Color){245, 158,  11, 255 })
#define COL_CLOSED_BG   ((Color){ 36,  43,  49, 255 })
#define COL_CLOSED_BD   ((Color){ 98, 118, 132, 210 })
#define COL_PATH_BG     ((Color){ 16,  70,  55, 255 })
#define COL_PATH_BD     ((Color){ 16, 185, 129, 255 })
#define COL_GOLD        ((Color){250, 204,  21, 255 })
#define COL_SKY         ((Color){147, 197, 253, 255 })
#define COL_EMERALD     ((Color){ 34, 197,  94, 255 })
#define COL_AMBER       ((Color){245, 158,  11, 255 })
#define COL_RED         ((Color){248, 113, 113, 255 })
#define COL_RED_DARK    ((Color){127,  29,  29, 255 })
#define COL_TEXT        ((Color){244, 245, 248, 255 })
#define COL_MUTED       ((Color){172, 178, 190, 255 })

typedef struct {
    Font regular;
    Font bold;
    Font mono;
    bool loaded_custom;
} UIFonts;

void ui_load_fonts(UIFonts *f);
void ui_unload_fonts(UIFonts *f);

// Typography helpers
void ui_text(Font font, const char *txt, float x, float y, float size, Color col);
void ui_text_centered(Font font, const char *txt, Rectangle r, float size, Color col);
void ui_text_centered_fit(Font font, const char *txt, Rectangle r, float max_size, Color col);
void ui_text_wrapped(Font font, const char *txt, Rectangle r, float size, float line_h, Color col);

// Background & cards
void ui_draw_ocean_bg(int w, int h, float t);
void ui_draw_card(Rectangle r, Color fill, Color border);

// Controls
bool ui_button(Font font, Rectangle r, const char *label, bool active, Color accent);
bool ui_slider(Font font, Rectangle r, const char *label, float *val, float min_v, float max_v, const char *fmt);

// Procedural Maritime Vector Art
void ui_draw_star(Vector2 center, float outer_r, float inner_r, Color fill, Color outline, float rot_deg);
void ui_draw_ship(Vector2 center, float scale, float t, bool facing_left);
void ui_draw_storm_tile(Rectangle cell, float t);
void ui_draw_reef_tile(Rectangle cell);

// Grid Rendering + Mouse Hit Test
typedef struct {
    bool show_ghf;
    bool show_coords;
    bool highlight_best;
    GridPos hint_cell;
    bool interactive_open;
    float ship_progress;
    bool show_ship;
    bool show_teleport_arc;
} GridRenderOpts;

bool ui_draw_grid(const UIFonts *fonts, const SearchState *st, Rectangle bounds,
                  float t, const GridRenderOpts *opts, GridPos *out_hovered);

#endif // SAILOR_UI_H
