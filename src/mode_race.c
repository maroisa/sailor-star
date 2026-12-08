#include "mode_race.h"
#include <stdio.h>
#include <string.h>

void mode_race_reset(RaceModeState *m) {
    search_init(&m->astar,  &m->map, ALG_ASTAR,    false, 1.0f, BUG_NONE);
    search_init(&m->dijk,   &m->map, ALG_DIJKSTRA, false, 1.0f, BUG_NONE);
    search_init(&m->greedy, &m->map, ALG_GREEDY,   false, 1.0f, BUG_NONE);
    m->playing = false;
    m->accum = 0.0f;
    m->ship_a = m->ship_d = m->ship_g = 0.0f;
}

void mode_race_load_preset(RaceModeState *m, int idx) {
    m->preset = idx;
    m->map = map_scenario_6x6(idx);
    mode_race_reset(m);
}

void mode_race_init(RaceModeState *m) {
    memset(m, 0, sizeof(*m));
    m->speed = 6.0f;
    m->paint_val = -1;
    mode_race_load_preset(m, 2); // Start on Jebakan Greedy preset
}

void mode_race_update_draw(RaceModeState *m, const UIFonts *fonts,
                           int w, int h, float t, float dt) {
    float pad = 18.0f;
    float top = 84.0f;

    const char *pnames[5] = {
        "1. Laut Terbuka", "2. Karang Tengah", "3. Jebakan Greedy", "4. Labirin Karang", "5. Teluk Buntu"
    };
    float pw = ((float)w - 2.0f * pad - 4.0f * 10.0f) / 5.0f;
    for (int i = 0; i < 5; i++) {
        Rectangle pr = { pad + i * (pw + 10.0f), top, pw, 38.0f };
        if (ui_button(fonts->bold, pr, pnames[i], m->preset == i, COL_GOLD)) {
            mode_race_load_preset(m, i);
        }
    }

    float r2y = top + 48.0f;
    if (ui_button(fonts->bold, (Rectangle){pad, r2y, 160, 40},
                  m->playing ? "Pause (Spc)" : "Play Race (Spc)", m->playing, COL_EMERALD) ||
        IsKeyPressed(KEY_SPACE)) {
        if (m->astar.finished && m->dijk.finished && m->greedy.finished) {
            mode_race_reset(m);
        }
        m->playing = !m->playing;
    }
    if (ui_button(fonts->bold, (Rectangle){pad + 170, r2y, 126, 40}, "Step (->)", false, COL_GOLD) ||
        IsKeyPressed(KEY_RIGHT)) {
        m->playing = false;
        search_step(&m->astar);
        search_step(&m->dijk);
        search_step(&m->greedy);
    }
    if (ui_button(fonts->bold, (Rectangle){pad + 306, r2y, 114, 40}, "Reset (R)", false, COL_AMBER) ||
        IsKeyPressed(KEY_R)) {
        mode_race_reset(m);
    }
    ui_slider(fonts->bold, (Rectangle){pad + 438, r2y - 2, 240, 40},
              "Kecepatan", &m->speed, 1.0f, 18.0f, "%s: %.0f /dtk");

    ui_text(fonts->regular,
            "Klik & seret petak laut di papan mana pun untuk melukis/menghapus Karang (#)!",
            pad + 696, r2y + 10, 16.0f, COL_MUTED);

    if (m->playing) {
        m->accum += dt * m->speed;
        while (m->accum >= 1.0f) {
            m->accum -= 1.0f;
            bool a = search_step(&m->astar);
            bool d = search_step(&m->dijk);
            bool g = search_step(&m->greedy);
            if (!a && !d && !g) {
                m->playing = false;
                break;
            }
        }
    }

    if (m->astar.found)  { m->ship_a += dt * 0.45f; if (m->ship_a > 1.0f) m->ship_a = 0.0f; }
    if (m->dijk.found)   { m->ship_d += dt * 0.45f; if (m->ship_d > 1.0f) m->ship_d = 0.0f; }
    if (m->greedy.found) { m->ship_g += dt * 0.45f; if (m->ship_g > 1.0f) m->ship_g = 0.0f; }
    if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT)) m->paint_val = -1;

    float board_y = r2y + 52.0f;
    float board_h = (float)h - board_y - 78.0f;
    float cw = ((float)w - 2.0f * pad - 2.0f * 14.0f) / 3.0f;

    SearchState *sts[3] = { &m->astar, &m->dijk, &m->greedy };
    float progs[3]      = { m->ship_a, m->ship_d, m->ship_g };
    const char *titles[3] = {
        "A* (A-STAR)  |  f = g + h",
        "DIJKSTRA  |  f = g  (h = 0)",
        "GREEDY BEST-FIRST  |  f = h"
    };
    Color accents[3] = { COL_EMERALD, COL_SKY, COL_AMBER };

    for (int i = 0; i < 3; i++) {
        Rectangle card = { pad + i * (cw + 14.0f), board_y, cw, board_h };
        ui_draw_card(card, COL_PANEL, accents[i]);

        Rectangle hdr = { card.x + 8, card.y + 8, card.width - 16, 38 };
        DrawRectangleRounded(hdr, 0.2f, 6, ColorAlpha(accents[i], 0.18f));
        ui_text_centered_fit(fonts->bold, titles[i], hdr, 18.0f, accents[i]);

        Rectangle gbounds = { card.x + 14, card.y + 54, card.width - 28, card.height - 170 };
        GridRenderOpts ro = {
            .show_ghf = true, .show_coords = false, .highlight_best = false,
            .interactive_open = false, .ship_progress = progs[i], .show_ship = true, .show_teleport_arc = false
        };
        GridPos hov = {-1, -1};
        if (ui_draw_grid(fonts, sts[i], gbounds, t, &ro, &hov)) {
            bool not_sg = !(hov.r == m->map.start.r && hov.c == m->map.start.c) &&
                          !(hov.r == m->map.goal.r  && hov.c == m->map.goal.c);
            if (not_sg && IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
                if (m->paint_val == -1) {
                    m->paint_val = (m->map.tiles[hov.r][hov.c] == TILE_REEF) ? TILE_WATER : TILE_REEF;
                }
                if (m->map.tiles[hov.r][hov.c] != m->paint_val) {
                    m->map.tiles[hov.r][hov.c] = m->paint_val;
                    mode_race_reset(m);
                }
            }
        }

        Rectangle foot = { card.x + 12, card.y + card.height - 106, card.width - 24, 96 };
        ui_draw_card(foot, COL_PANEL_DARK, COL_PANEL_BD);

        SearchState *s = sts[i];
        char l1[96], l2[112];
        if (!s->finished) {
            snprintf(l1, sizeof(l1), "Status: Mencari...  |  Node: %d", s->expanded_count);
            snprintf(l2, sizeof(l2), "Tekan Play (Space) atau Step (->).");
        } else if (!s->found) {
            snprintf(l1, sizeof(l1), "BUNTU (None)  |  Node: %d", s->expanded_count);
            snprintf(l2, sizeof(l2), "Berhenti aman saat Open Set kosong.");
        } else {
            snprintf(l1, sizeof(l1), "Cost: %.0f langkah  |  Node: %d", s->final_cost, s->expanded_count);
            if (i == 0 && m->dijk.finished && m->dijk.expanded_count > 0) {
                float pct = 100.0f * (float)(m->dijk.expanded_count - s->expanded_count) / (float)m->dijk.expanded_count;
                snprintf(l2, sizeof(l2), "OPTIMAL! Hemat %.1f%% node vs Dijkstra.", pct);
            } else if (i == 1) {
                snprintf(l2, sizeof(l2), "Optimal, tetapi menyebar rata ke segala arah.");
            } else {
                if (m->astar.found && s->final_cost > m->astar.final_cost + 0.05f) {
                    snprintf(l2, sizeof(l2), "GAGAL OPTIMAL! Lebih jauh +%.0f langkah!", s->final_cost - m->astar.final_cost);
                } else {
                    snprintf(l2, sizeof(l2), "Cepat membidik tujuan (rawan jebakan).");
                }
            }
        }
        bool is_subopt = (i == 2 && s->found && m->astar.found && s->final_cost > m->astar.final_cost + 0.05f);
        ui_text(fonts->bold, l1, foot.x + 12, foot.y + 12, 16.5f, COL_TEXT);
        ui_text_wrapped(fonts->bold, l2, (Rectangle){foot.x + 12, foot.y + 42, foot.width - 24, 48},
                        16.0f, 21.0f, is_subopt ? COL_RED : (i == 0 && s->found ? COL_EMERALD : COL_MUTED));
    }

    Rectangle bot = { pad, (float)h - 66, (float)w - 2.0f * pad, 50 };
    ui_draw_card(bot, COL_PANEL_DARK, COL_PANEL_BD);
    char sum[256];
    if (m->astar.finished && m->dijk.finished && m->greedy.finished) {
        if (!m->astar.found) {
            snprintf(sum, sizeof(sum), "KESIMPULAN (%s): Semua algoritma berhenti aman (None) setelah mengecek %d petak terjangkau.",
                     map_scenario_name(m->preset), m->astar.expanded_count);
        } else {
            float pct = 100.0f * (float)(m->dijk.expanded_count - m->astar.expanded_count) / (float)m->dijk.expanded_count;
            if (m->greedy.final_cost > m->astar.final_cost + 0.05f) {
                snprintf(sum, sizeof(sum), "KESIMPULAN: A* MENANG MUTLAK! Optimal %.0f langkah (hemat %.1f%% vs Dijkstra), sedangkan Greedy terjebak %.0f langkah!",
                         m->astar.final_cost, pct, m->greedy.final_cost);
            } else {
                snprintf(sum, sizeof(sum), "KESIMPULAN: A* menemukan rute terpendek %.0f langkah hanya dengan %d node — hemat %.1f%% vs Dijkstra (%d node)!",
                         m->astar.final_cost, m->astar.expanded_count, pct, m->dijk.expanded_count);
            }
        }
    } else {
        snprintf(sum, sizeof(sum), "Peta Aktif: %s  —  Tekan 'Play Race (Space)' untuk melihat balapan A* vs Dijkstra vs Greedy!",
                 map_scenario_name(m->preset));
    }
    ui_text_centered_fit(fonts->bold, sum, bot, 17.5f, COL_GOLD);
}
