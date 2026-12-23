#ifndef SAILOR_MODE_MATERI_H
#define SAILOR_MODE_MATERI_H

#include "astar.h"
#include "ui.h"
#include <stdbool.h>

#define MATERI_SLIDE_COUNT 5

typedef enum {
    MATERI_NAV_NONE   = 0,
    MATERI_NAV_MANUAL = 1,
    MATERI_NAV_RACE   = 2,
    MATERI_NAV_LAB    = 3
} MateriNavAction;

typedef struct {
    int slide;              // 0..4

    // Slide 1: Grid 2D & Ketetanggaan
    SearchState s1_grid;
    GridPos s1_sel;
    bool s1_diag;

    // Slide 2: Evaluasi f(n) = g(n) + h(n)
    SearchState s2_astar;
    GridPos s2_sel;

    // Slide 3: Heuristik & Syarat Admissible
    int s3_mode;            // 0 = w=1.0 (Admissible), 1 = w=2.5 (Overestimate), 2 = 8-Arah Euclidean
    SearchState s3_st;
    SearchState s3_opt;
    float s3_ship;

    // Slide 4: Alur Open Set, Closed Set, & came_from
    SearchState s4_st;
    bool s4_playing;
    float s4_accum;
    float s4_ship;
} MateriModeState;

void mode_materi_init(MateriModeState *m);
MateriNavAction mode_materi_update_draw(MateriModeState *m, const UIFonts *fonts,
                                        int w, int h, float t, float dt);

#endif // SAILOR_MODE_MATERI_H
