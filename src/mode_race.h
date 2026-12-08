#ifndef SAILOR_MODE_RACE_H
#define SAILOR_MODE_RACE_H

#include "astar.h"
#include "ui.h"
#include <stdbool.h>

typedef struct {
    int preset;
    GridMap map;
    SearchState astar;
    SearchState dijk;
    SearchState greedy;
    bool playing;
    float speed;
    float accum;
    float ship_a;
    float ship_d;
    float ship_g;
    int paint_val; // -1 idle, 0 erase, 1 reef
} RaceModeState;

void mode_race_init(RaceModeState *m);
void mode_race_load_preset(RaceModeState *m, int idx);
void mode_race_reset(RaceModeState *m);
void mode_race_update_draw(RaceModeState *m, const UIFonts *fonts,
                           int w, int h, float t, float dt);

#endif // SAILOR_MODE_RACE_H
