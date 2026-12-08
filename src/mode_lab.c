#include "mode_lab.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

void mode_lab_recompute(LabModeState *m) {
    search_init(&m->st, &m->map, ALG_ASTAR, m->diag, m->weight, BUG_NONE);
    search_run_all(&m->st);
    search_init(&m->optimal, &m->map, ALG_ASTAR, m->diag, 1.0f, BUG_NONE);
    search_run_all(&m->optimal);
    m->ship_prog = 0.0f;
}

void mode_lab_init(LabModeState *m) {
    memset(m, 0, sizeof(*m));
    m->map = map_terrain_8x10();
    m->brush = TILE_STORM;
    m->diag = false;
    m->weight = 1.0f;
    mode_lab_recompute(m);
}

void mode_lab_update_draw(LabModeState *m, const UIFonts *fonts,
                          int w, int h, float t, float dt) {
    float pad = 20.0f;
    float top = 86.0f;
    float right_w = 480.0f;
    float left_w = (float)w - right_w - 3.0f * pad;

    Rectangle map_card = { pad, top, left_w, (float)h - top - 20.0f };
    ui_draw_card(map_card, COL_PANEL, COL_PANEL_BD);
    ui_text(fonts->bold, "PETA EKSPERIMEN 8 x 10  (Klik & Seret untuk Melukis Medan)",
            map_card.x + 16, map_card.y + 12, 18.5f, COL_GOLD);

    if (m->st.found) {
        m->ship_prog += dt * 0.35f;
        if (m->ship_prog > 1.0f) m->ship_prog = 0.0f;
    }

    GridRenderOpts ro = {
        .show_ghf = true, .show_coords = false, .highlight_best = false,
        .interactive_open = false, .ship_progress = m->ship_prog, .show_ship = true, .show_teleport_arc = false
    };
    GridPos hov = {-1, -1};
    Rectangle gbounds = { map_card.x + 16, map_card.y + 48, map_card.width - 32, map_card.height - 64 };
    if (ui_draw_grid(fonts, &m->st, gbounds, t, &ro, &hov)) {
        if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
            bool changed = false;
            bool is_s = (hov.r == m->map.start.r && hov.c == m->map.start.c);
            bool is_g = (hov.r == m->map.goal.r  && hov.c == m->map.goal.c);
            if (m->brush == 3 && !is_g && m->map.tiles[hov.r][hov.c] != TILE_REEF) {
                if (!is_s) { m->map.start = hov; changed = true; }
            } else if (m->brush == 4 && !is_s && m->map.tiles[hov.r][hov.c] != TILE_REEF) {
                if (!is_g) { m->map.goal = hov; changed = true; }
            } else if (m->brush <= 2 && !is_s && !is_g) {
                if (m->map.tiles[hov.r][hov.c] != m->brush) {
                    m->map.tiles[hov.r][hov.c] = m->brush;
                    changed = true;
                }
            }
            if (changed) mode_lab_recompute(m);
        }
    }

    float rx = pad + left_w + pad;
    Rectangle ctrl = { rx, top, right_w, (float)h - top - 20.0f };
    ui_draw_card(ctrl, COL_PANEL, COL_PANEL_BD);

    float cy = ctrl.y + 14.0f;
    ui_text(fonts->bold, "1. KUAS MEDAN LAUT", ctrl.x + 16, cy, 18.0f, COL_GOLD);
    cy += 30.0f;

    const char *brushes[5] = { "Laut (1)", "Karang (#)", "Badai (~3)", "Kapal (S)", "Bintang (G)" };
    Color bcols[5] = { COL_SKY, COL_REEF_HI, COL_STORM_RING, COL_EMERALD, COL_GOLD };
    float bw = (right_w - 44.0f) / 3.0f;
    for (int i = 0; i < 5; i++) {
        int row = i / 3, col = i % 3;
        Rectangle br = { ctrl.x + 16 + col * (bw + 6), cy + row * 44, bw, 37 };
        if (ui_button(fonts->bold, br, brushes[i], m->brush == i, bcols[i])) {
            m->brush = i;
        }
    }
    if (ui_button(fonts->bold, (Rectangle){ctrl.x + 16 + 2 * (bw + 6), cy + 44, bw, 37}, "Reset Peta", false, COL_AMBER)) {
        m->map = map_terrain_8x10();
        m->weight = 1.0f;
        m->diag = false;
        mode_lab_recompute(m);
    }

    cy += 100.0f;
    ui_text(fonts->bold, "2. ARAH GERAK & HEURISTIK", ctrl.x + 16, cy, 18.0f, COL_GOLD);
    cy += 30.0f;
    float hw = (right_w - 38.0f) * 0.5f;
    if (ui_button(fonts->bold, (Rectangle){ctrl.x + 16, cy, hw, 40}, "4-Arah (Manhattan)", !m->diag, COL_EMERALD)) {
        m->diag = false;
        mode_lab_recompute(m);
    }
    if (ui_button(fonts->bold, (Rectangle){ctrl.x + 22 + hw, cy, hw, 40}, "8-Arah (Euclidean)", m->diag, COL_SKY)) {
        m->diag = true;
        mode_lab_recompute(m);
    }

    cy += 56.0f;
    ui_text(fonts->bold, "3. UJI ADMISSIBLE: f = g + w * h", ctrl.x + 16, cy, 18.0f, COL_GOLD);
    cy += 28.0f;
    if (ui_slider(fonts->bold, (Rectangle){ctrl.x + 16, cy, right_w - 32, 40},
                  "Bobot Heuristik (w)", &m->weight, 0.0f, 4.0f, "%s = %.2f")) {
        mode_lab_recompute(m);
    }
    cy += 48.0f;
    float qw = (right_w - 44.0f) / 3.0f;
    if (ui_button(fonts->bold, (Rectangle){ctrl.x + 16, cy, qw, 34}, "w=0 (Dijk)", fabsf(m->weight) < 0.05f, COL_SKY)) {
        m->weight = 0.0f;
        mode_lab_recompute(m);
    }
    if (ui_button(fonts->bold, (Rectangle){ctrl.x + 22 + qw, cy, qw, 34}, "w=1 (A*)", fabsf(m->weight - 1.0f) < 0.05f, COL_EMERALD)) {
        m->weight = 1.0f;
        mode_lab_recompute(m);
    }
    if (ui_button(fonts->bold, (Rectangle){ctrl.x + 28 + 2 * qw, cy, qw, 34}, "w=3 (Over)", fabsf(m->weight - 3.0f) < 0.1f, COL_RED)) {
        m->weight = 3.0f;
        mode_lab_recompute(m);
    }

    cy += 50.0f;
    Rectangle tel = { ctrl.x + 14, cy, right_w - 28, ctrl.y + ctrl.height - cy - 14 };
    bool broken_opt = (m->st.found && m->optimal.found &&
                       m->st.final_cost > m->optimal.final_cost + 0.05f);
    Color badge_c = broken_opt ? COL_RED : (m->weight > 1.02f ? COL_AMBER : COL_EMERALD);
    ui_draw_card(tel, COL_PANEL_DARK, badge_c);

    const char *status_lbl = !m->st.found ? "JALUR TERTUTUP KARANG!"
                           : broken_opt ? "NON-ADMISSIBLE! SUBOPTIMAL"
                           : (m->weight > 1.02f ? "OVERESTIMATE (w > 1, RAWAN)"
                           : (m->weight < 0.05f ? "DIJKSTRA (OPTIMAL, BOROS)"
                           : "ADMISSIBLE & OPTIMAL (A*)"));
    Rectangle badge_r = { tel.x + 10, tel.y + 10, tel.width - 20, 36 };
    DrawRectangleRounded(badge_r, 0.2f, 6, ColorAlpha(badge_c, 0.20f));
    ui_text_centered_fit(fonts->bold, status_lbl, badge_r, 16.5f, badge_c);

    char b1[96], b2[96], b3[96];
    if (m->st.found) {
        snprintf(b1, sizeof(b1), "Biaya Saat Ini  : %.2f", m->st.final_cost);
        snprintf(b2, sizeof(b2), "Biaya Optimal   : %.2f (w=1.0)", m->optimal.final_cost);
        snprintf(b3, sizeof(b3), "Node Diekspansi : %d (Base: %d)", m->st.expanded_count, m->optimal.expanded_count);
    } else {
        snprintf(b1, sizeof(b1), "Biaya Saat Ini  : Tidak Ada");
        snprintf(b2, sizeof(b2), "Biaya Optimal   : Tidak Ada");
        snprintf(b3, sizeof(b3), "Node Diekspansi : %d", m->st.expanded_count);
    }
    ui_text(fonts->mono, b1, tel.x + 14, tel.y + 58, 17.0f, broken_opt ? COL_RED : COL_TEXT);
    ui_text(fonts->mono, b2, tel.x + 14, tel.y + 84, 17.0f, COL_EMERALD);
    ui_text(fonts->mono, b3, tel.x + 14, tel.y + 110, 17.0f, COL_GOLD);

    ui_text_wrapped(fonts->regular,
                    "Catatan Jalur C:\nArus Badai (~3) berbiaya 3x laut tenang. Pada w=1.0, Manhattan/Euclidean tetap ADMISSIBLE karena biaya langkah minimum = 1. Geser w > 2 untuk menguji overestimate!",
                    (Rectangle){tel.x + 14, tel.y + 146, tel.width - 28, tel.height - 156},
                    16.0f, 21.0f, COL_MUTED);
}
