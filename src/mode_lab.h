#ifndef SAILOR_MODE_LAB_H
#define SAILOR_MODE_LAB_H

#include "astar.h"
#include "ui.h"
#include <stdbool.h>

typedef struct {
    GridMap map;
    SearchState st;
    SearchState optimal; // Baseline w=1.0
    int brush;           // 0=water, 1=reef, 2=storm, 3=start, 4=goal
    bool diag;
    float weight;
    float ship_prog;
} LabModeState;

void mode_lab_init(LabModeState *m);
void mode_lab_recompute(LabModeState *m);
void mode_lab_update_draw(LabModeState *m, const UIFonts *fonts,
                          int w, int h, float t, float dt);

#endif // SAILOR_MODE_LAB_H
