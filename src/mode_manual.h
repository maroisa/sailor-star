#ifndef SAILOR_MODE_MANUAL_H
#define SAILOR_MODE_MANUAL_H

#include "astar.h"
#include "ui.h"
#include <stdbool.h>

typedef struct {
    int map_idx;        // 0 = LKPD 4x4, 1 = Bahan 5x6
    SearchState st;
    int correct;
    int attempts;
    int streak;
    bool show_hint;
    float ship_prog;
    char feedback[240];
    Color fb_color;
} ManualModeState;

void mode_manual_init(ManualModeState *m);
void mode_manual_reset(ManualModeState *m);
void mode_manual_update_draw(ManualModeState *m, const UIFonts *fonts,
                             int w, int h, float t, float dt);

#endif // SAILOR_MODE_MANUAL_H
