#include "raylib.h"
#include "ui.h"
#include "mode_materi.h"
#include "mode_manual.h"
#include "mode_race.h"
#include "mode_lab.h"
#include <math.h>
#include <string.h>

#if defined(PLATFORM_WEB)
    #include <emscripten/emscripten.h>
    #include <emscripten/html5.h>
#endif

typedef enum {
    SCREEN_MATERI = 0,
    SCREEN_MANUAL = 1,
    SCREEN_RACE   = 2,
    SCREEN_LAB    = 3
} AppScreen;

typedef struct {
    AppScreen screen;
    UIFonts fonts;
    float time;
    MateriModeState materi;
    ManualModeState manual;
    RaceModeState   race;
    LabModeState    lab;
} App;

static App g_app;

static void draw_header(App *app, int w) {
    DrawRectangle(0, 0, w, 72, COL_PANEL_DARK);
    DrawLineEx((Vector2){0, 72}, (Vector2){(float)w, 72}, 2.0f, COL_PANEL_BD);

    ui_draw_star((Vector2){36, 36}, 20.0f, 9.0f, COL_GOLD, (Color){180, 83, 9, 255}, sinf(app->time) * 10.0f);
    ui_draw_ship((Vector2){74, 38}, 0.68f, app->time, false);
    ui_text(app->fonts.bold, "SAILOR STAR", 106, 11, 27.0f, COL_GOLD);
    ui_text(app->fonts.regular, "Lab Interaktif Algoritma A* (Pathfinding 2D)", 106, 42, 15.5f, COL_MUTED);

    const char *tabs[4] = {
        "Materi A*", "Manual CPU", "Triple Race", "Terrain Lab"
    };
    Color tab_cols[4] = { COL_GOLD, COL_AMBER, COL_EMERALD, COL_SKY };
    float tw = 158.0f;
    float tgap = 10.0f;
    float start_x = (float)w - (4.0f * tw + 3.0f * tgap) - 20.0f;
    for (int i = 0; i < 4; i++) {
        Rectangle r = { start_x + i * (tw + tgap), 15.0f, tw, 42.0f };
        if (ui_button(app->fonts.bold, r, tabs[i], app->screen == (AppScreen)i, tab_cols[i])) {
            app->screen = (AppScreen)i;
        }
    }

    if (IsKeyPressed(KEY_ONE))   app->screen = SCREEN_MATERI;
    if (IsKeyPressed(KEY_TWO))   app->screen = SCREEN_MANUAL;
    if (IsKeyPressed(KEY_THREE)) app->screen = SCREEN_RACE;
    if (IsKeyPressed(KEY_FOUR))  app->screen = SCREEN_LAB;
}

static void update_draw_frame(void) {
#if defined(PLATFORM_WEB)
    double cw = 0.0, ch = 0.0;
    if (emscripten_get_element_css_size("#canvas", &cw, &ch) == EMSCRIPTEN_RESULT_SUCCESS) {
        int bw = (int)cw;
        int bh = (int)ch;
        if (bw > 200 && bh > 200 && (bw != GetScreenWidth() || bh != GetScreenHeight())) {
            SetWindowSize(bw, bh);
        }
    }
#endif

    float dt = GetFrameTime();
    if (dt > 0.05f) dt = 0.05f;
    g_app.time += dt;

    int w = GetScreenWidth();
    int h = GetScreenHeight();

    BeginDrawing();
    ui_draw_ocean_bg(w, h, g_app.time);
    draw_header(&g_app, w);

    switch (g_app.screen) {
        case SCREEN_MATERI: {
            MateriNavAction act = mode_materi_update_draw(&g_app.materi, &g_app.fonts, w, h, g_app.time, dt);
            if (act == MATERI_NAV_MANUAL)      g_app.screen = SCREEN_MANUAL;
            else if (act == MATERI_NAV_RACE)   g_app.screen = SCREEN_RACE;
            else if (act == MATERI_NAV_LAB)    g_app.screen = SCREEN_LAB;
            break;
        }
        case SCREEN_MANUAL:
            mode_manual_update_draw(&g_app.manual, &g_app.fonts, w, h, g_app.time, dt);
            break;
        case SCREEN_RACE:
            mode_race_update_draw(&g_app.race, &g_app.fonts, w, h, g_app.time, dt);
            break;
        case SCREEN_LAB:
            mode_lab_update_draw(&g_app.lab, &g_app.fonts, w, h, g_app.time, dt);
            break;
    }
    EndDrawing();
}

int main(void) {
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT);
#if defined(PLATFORM_WEB)
    double cw = 1440.0, ch = 860.0;
    emscripten_get_element_css_size("#canvas", &cw, &ch);
    int init_w = (cw >= 640.0) ? (int)cw : 1440;
    int init_h = (ch >= 480.0) ? (int)ch : 860;
    InitWindow(init_w, init_h, "Sailor Star — Interactive A* Pathfinding Lab");
#else
    InitWindow(1440, 860, "Sailor Star — Interactive A* Pathfinding Lab");
    SetWindowMinSize(1240, 760);
#endif

    memset(&g_app, 0, sizeof(g_app));
    ui_load_fonts(&g_app.fonts);

    g_app.screen = SCREEN_MATERI;
    mode_materi_init(&g_app.materi);
    mode_manual_init(&g_app.manual);
    mode_race_init(&g_app.race);
    mode_lab_init(&g_app.lab);

#if defined(PLATFORM_WEB)
    emscripten_set_main_loop(update_draw_frame, 0, 1);
#else
    SetTargetFPS(60);
    while (!WindowShouldClose()) {
        update_draw_frame();
    }
#endif

    ui_unload_fonts(&g_app.fonts);
    CloseWindow();
    return 0;
}
