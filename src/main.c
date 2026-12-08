#include "raylib.h"
#include "ui.h"
#include "mode_manual.h"
#include "mode_race.h"
#include "mode_lab.h"
#include "mode_bugs.h"
#include <math.h>
#include <string.h>

typedef enum {
    SCREEN_MANUAL = 0,
    SCREEN_RACE   = 1,
    SCREEN_LAB    = 2,
    SCREEN_BUGS   = 3
} AppScreen;

typedef struct {
    AppScreen screen;
    UIFonts fonts;
    float time;
    ManualModeState manual;
    RaceModeState   race;
    LabModeState    lab;
    BugModeState    bugs;
} App;

static void draw_header(App *app, int w) {
    DrawRectangle(0, 0, w, 72, COL_PANEL_DARK);
    DrawLineEx((Vector2){0, 72}, (Vector2){(float)w, 72}, 2.0f, COL_PANEL_BD);

    ui_draw_star((Vector2){36, 36}, 20.0f, 9.0f, COL_GOLD, (Color){180, 83, 9, 255}, sinf(app->time) * 10.0f);
    ui_draw_ship((Vector2){74, 38}, 0.68f, app->time, false);
    ui_text(app->fonts.bold, "SAILOR STAR", 106, 11, 27.0f, COL_GOLD);
    ui_text(app->fonts.regular, "Lab Interaktif Algoritma A* (Pathfinding 2D)", 106, 42, 15.5f, COL_MUTED);

    const char *tabs[4] = {
        "1. Manual CPU", "2. Triple Race", "3. Terrain Lab", "4. Bug Clinic"
    };
    Color tab_cols[4] = { COL_GOLD, COL_EMERALD, COL_SKY, (Color){244, 114, 182, 255} };
    float tw = 178.0f;
    float tgap = 10.0f;
    float start_x = (float)w - (4.0f * tw + 3.0f * tgap) - 20.0f;
    for (int i = 0; i < 4; i++) {
        Rectangle r = { start_x + i * (tw + tgap), 15.0f, tw, 42.0f };
        if (ui_button(app->fonts.bold, r, tabs[i], app->screen == (AppScreen)i, tab_cols[i])) {
            app->screen = (AppScreen)i;
        }
    }

    if (IsKeyPressed(KEY_ONE))   app->screen = SCREEN_MANUAL;
    if (IsKeyPressed(KEY_TWO))   app->screen = SCREEN_RACE;
    if (IsKeyPressed(KEY_THREE)) app->screen = SCREEN_LAB;
    if (IsKeyPressed(KEY_FOUR))  app->screen = SCREEN_BUGS;
}

int main(void) {
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT);
    InitWindow(1440, 860, "Sailor Star — Interactive A* Pathfinding Lab");
    SetWindowMinSize(1240, 760);
    SetTargetFPS(60);

    App app;
    memset(&app, 0, sizeof(app));
    ui_load_fonts(&app.fonts);

    app.screen = SCREEN_MANUAL;
    mode_manual_init(&app.manual);
    mode_race_init(&app.race);
    mode_lab_init(&app.lab);
    mode_bugs_init(&app.bugs);

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();
        if (dt > 0.05f) dt = 0.05f;
        app.time += dt;

        int w = GetScreenWidth();
        int h = GetScreenHeight();

        BeginDrawing();
        ui_draw_ocean_bg(w, h, app.time);
        draw_header(&app, w);

        switch (app.screen) {
            case SCREEN_MANUAL:
                mode_manual_update_draw(&app.manual, &app.fonts, w, h, app.time, dt);
                break;
            case SCREEN_RACE:
                mode_race_update_draw(&app.race, &app.fonts, w, h, app.time, dt);
                break;
            case SCREEN_LAB:
                mode_lab_update_draw(&app.lab, &app.fonts, w, h, app.time, dt);
                break;
            case SCREEN_BUGS:
                mode_bugs_update_draw(&app.bugs, &app.fonts, w, h, app.time, dt);
                break;
        }
        EndDrawing();
    }

    ui_unload_fonts(&app.fonts);
    CloseWindow();
    return 0;
}
