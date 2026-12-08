#ifndef SAILOR_MODE_BUGS_H
#define SAILOR_MODE_BUGS_H

#include "astar.h"
#include "ui.h"
#include <stdbool.h>

typedef struct {
    int active_case;
    bool fixed[4];
    SearchState st;
    float accum;
    float ship_prog;
    char feedback[240];
    Color fb_color;
} BugModeState;

void mode_bugs_init(BugModeState *m);
void mode_bugs_reload(BugModeState *m);
void mode_bugs_update_draw(BugModeState *m, const UIFonts *fonts,
                           int w, int h, float t, float dt);

#endif // SAILOR_MODE_BUGS_H
