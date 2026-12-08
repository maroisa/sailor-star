#include "mode_manual.h"
#include <stdio.h>
#include <string.h>

void mode_manual_reset(ManualModeState *m) {
    GridMap gm = (m->map_idx == 0) ? map_lkpd_4x4() : map_bahan_5x6();
    search_init(&m->st, &gm, ALG_ASTAR, false, 1.0f, BUG_NONE);
    m->correct = 0;
    m->attempts = 0;
    m->streak = 0;
    m->show_hint = false;
    m->ship_prog = 0.0f;
    snprintf(m->feedback, sizeof(m->feedback),
             "Klik kotak emas (Open Set) dengan nilai f(n) = g(n) + h(n) terkecil untuk mengekspansinya!");
    m->fb_color = COL_GOLD;
}

void mode_manual_init(ManualModeState *m) {
    memset(m, 0, sizeof(*m));
    m->map_idx = 0;
    mode_manual_reset(m);
}

void mode_manual_update_draw(ManualModeState *m, const UIFonts *fonts,
                             int w, int h, float t, float dt) {
    float pad = 20.0f;
    float top = 86.0f;
    float left_w = (float)w * 0.52f;
    float right_x = pad + left_w + 18.0f;
    float right_w = (float)w - right_x - pad;

    // Toolbar
    float b_gap = 8.0f;
    float bw1 = (left_w - 4.0f * b_gap) * 0.21f;
    float bw2 = (left_w - 4.0f * b_gap) * 0.22f;
    float bw3 = (left_w - 4.0f * b_gap) * 0.16f;
    float bw4 = (left_w - 4.0f * b_gap) * 0.24f;
    float bw5 = (left_w - 4.0f * b_gap) - (bw1 + bw2 + bw3 + bw4);
    float bx = pad;

    if (ui_button(fonts->bold, (Rectangle){bx, top, bw1, 40}, "LKPD 4x4", m->map_idx == 0, COL_GOLD)) {
        m->map_idx = 0;
        mode_manual_reset(m);
    }
    bx += bw1 + b_gap;
    if (ui_button(fonts->bold, (Rectangle){bx, top, bw2, 40}, "Bahan 5x6", m->map_idx == 1, COL_GOLD)) {
        m->map_idx = 1;
        mode_manual_reset(m);
    }
    bx += bw2 + b_gap;
    if (ui_button(fonts->bold, (Rectangle){bx, top, bw3, 40}, "Hint (H)", m->show_hint, COL_AMBER) || IsKeyPressed(KEY_H)) {
        m->show_hint = !m->show_hint;
    }
    bx += bw3 + b_gap;
    if (ui_button(fonts->bold, (Rectangle){bx, top, bw4, 40}, "Auto-Step (Spc)", false, COL_EMERALD) || IsKeyPressed(KEY_SPACE)) {
        if (!m->st.finished) {
            GridPos best;
            if (search_get_best_open(&m->st, &best)) {
                search_expand_cell(&m->st, best);
                m->show_hint = false;
                if (m->st.found) {
                    snprintf(m->feedback, sizeof(m->feedback),
                             "BINTANG TERCAPAI! Jalur terpendek = %.0f langkah dengan %d node diekspansi!",
                             m->st.final_cost, m->st.expanded_count);
                    m->fb_color = COL_EMERALD;
                } else {
                    snprintf(m->feedback, sizeof(m->feedback),
                             "Auto-Step mengekspansi (%d,%d) dengan f=%.0f (g=%.0f + h=%.0f).",
                             best.r, best.c, m->st.f_score[best.r][best.c],
                             m->st.g_score[best.r][best.c], m->st.h_score[best.r][best.c]);
                    m->fb_color = COL_GOLD;
                }
            }
        }
    }
    bx += bw4 + b_gap;
    if (ui_button(fonts->bold, (Rectangle){bx, top, bw5, 40}, "Reset (R)", false, COL_RED) || IsKeyPressed(KEY_R)) {
        mode_manual_reset(m);
    }

    // Grid Card
    Rectangle grid_card = { pad, top + 52, left_w, (float)h - top - 154 };
    ui_draw_card(grid_card, COL_PANEL, COL_PANEL_BD);

    GridPos best_open = {0, 0};
    bool has_best = search_get_best_open(&m->st, &best_open);
    if (m->st.found) {
        m->ship_prog += dt * 0.42f;
        if (m->ship_prog > 1.0f) m->ship_prog = 0.0f;
    }

    GridRenderOpts ro = {
        .show_ghf = true,
        .show_coords = true,
        .highlight_best = m->show_hint && has_best && !m->st.finished,
        .hint_cell = best_open,
        .interactive_open = !m->st.finished,
        .ship_progress = m->ship_prog,
        .show_ship = true,
        .show_teleport_arc = false
    };

    GridPos hov = {-1, -1};
    Rectangle grid_inner = { grid_card.x + 18, grid_card.y + 18, grid_card.width - 36, grid_card.height - 36 };
    bool is_hov = ui_draw_grid(fonts, &m->st, grid_inner, t, &ro, &hov);

    if (is_hov && !m->st.finished && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        if (m->st.in_open[hov.r][hov.c] && !m->st.in_closed[hov.r][hov.c]) {
            m->attempts++;
            if (search_is_optimal_open_choice(&m->st, hov)) {
                m->correct++;
                m->streak++;
                m->show_hint = false;
                float fv = m->st.f_score[hov.r][hov.c];
                float gv = m->st.g_score[hov.r][hov.c];
                float hv = m->st.h_score[hov.r][hov.c];
                search_expand_cell(&m->st, hov);
                if (m->st.found) {
                    snprintf(m->feedback, sizeof(m->feedback),
                             "LUAR BIASA! Bintang Mercusuar tercapai! Jalur optimal = %.0f langkah (%d node diekspansi).",
                             m->st.final_cost, m->st.expanded_count);
                    m->fb_color = COL_EMERALD;
                } else {
                    snprintf(m->feedback, sizeof(m->feedback),
                             "TEPAT! Node (%d,%d) bernilai f=%.0f terkecil (g=%.0f + h=%.0f). Tetangga baru masuk Open Set!",
                             hov.r, hov.c, fv, gv, hv);
                    m->fb_color = COL_EMERALD;
                }
            } else {
                m->streak = 0;
                m->show_hint = true;
                snprintf(m->feedback, sizeof(m->feedback),
                         "Belum terkecil! (%d,%d) punya f=%.0f, sedangkan di Open Set ada f=%.0f di (%d,%d). Cek kotak berkedip!",
                         hov.r, hov.c, m->st.f_score[hov.r][hov.c],
                         m->st.f_score[best_open.r][best_open.c], best_open.r, best_open.c);
                m->fb_color = COL_AMBER;
            }
        }
    }

    // Bottom Feedback Card
    Rectangle fb_card = { pad, (float)h - 90, left_w, 72 };
    ui_draw_card(fb_card, ColorAlpha(m->fb_color, 0.14f), m->fb_color);
    ui_text_wrapped(fonts->bold, m->feedback,
                    (Rectangle){fb_card.x + 14, fb_card.y + 11, fb_card.width - 28, fb_card.height - 16},
                    17.5f, 23.0f, COL_TEXT);

    // Right Panel: Mission + Stats
    Rectangle info_card = { right_x, top, right_w, 168 };
    ui_draw_card(info_card, COL_PANEL, COL_PANEL_BD);
    ui_text(fonts->bold, "MISI: JADILAH CPU ALGORITMA A*", info_card.x + 16, info_card.y + 12, 20.0f, COL_GOLD);
    ui_text_wrapped(fonts->regular,
                    "Setiap giliran, klik kotak emas (Open Set) dengan nilai f(n) = g(n) + h(n) paling kecil untuk diekspansi sampai kapal mencapai Bintang.",
                    (Rectangle){info_card.x + 16, info_card.y + 44, info_card.width - 32, 72},
                    17.0f, 22.0f, COL_TEXT);

    char stat_buf[128];
    float acc = (m->attempts > 0) ? (100.0f * m->correct / m->attempts) : 100.0f;
    snprintf(stat_buf, sizeof(stat_buf), "Akurasi: %.0f%% (%d/%d)  |  Streak: %d  |  Diekspansi: %d",
             acc, m->correct, m->attempts, m->streak, m->st.expanded_count);
    ui_text(fonts->bold, stat_buf, info_card.x + 16, info_card.y + 130, 17.0f, COL_GOLD);

    // Live Trace Table
    Rectangle trace_card = { right_x, top + 180, right_w, (float)h - top - 198 };
    ui_draw_card(trace_card, COL_PANEL, COL_PANEL_BD);
    ui_text(fonts->bold, "LIVE TRACE TABLE (LOG EKSPANSI A*)", trace_card.x + 16, trace_card.y + 12, 19.0f, COL_EMERALD);

    float ty = trace_card.y + 44;
    DrawRectangle((int)trace_card.x + 10, (int)ty, (int)trace_card.width - 20, 32, COL_PANEL_DARK);
    float cx[6] = {
        trace_card.x + 16,
        trace_card.x + trace_card.width * 0.13f,
        trace_card.x + trace_card.width * 0.30f,
        trace_card.x + trace_card.width * 0.42f,
        trace_card.x + trace_card.width * 0.54f,
        trace_card.x + trace_card.width * 0.66f
    };
    const char *hdrs[6] = { "Step", "Pop", "g(n)", "h(n)", "f(n)", "Keterangan" };
    for (int k = 0; k < 6; k++) ui_text(fonts->bold, hdrs[k], cx[k], ty + 6, 16.0f, COL_GOLD);

    float row_h = 30.0f;
    float list_y = ty + 36.0f;
    int max_vis = (int)((trace_card.y + trace_card.height - list_y - 46.0f) / row_h);
    if (max_vis < 1) max_vis = 1;
    int start_idx = (m->st.log_count > max_vis) ? (m->st.log_count - max_vis) : 0;

    for (int i = start_idx; i < m->st.log_count; i++) {
        TraceEntry *e = &m->st.log[i];
        float ry = list_y + (float)(i - start_idx) * row_h;
        if ((i % 2) == 1) {
            DrawRectangle((int)trace_card.x + 10, (int)ry, (int)trace_card.width - 20, (int)row_h, ColorAlpha(WHITE, 0.03f));
        }
        Color rc = e->reached_goal ? COL_EMERALD : COL_TEXT;
        char b0[12], b1[20], b2[12], b3[12], b4[12], b5[48];
        snprintf(b0, sizeof(b0), "#%d", e->step_no);
        snprintf(b1, sizeof(b1), "(%d,%d)", e->popped.r, e->popped.c);
        snprintf(b2, sizeof(b2), "%.0f", e->g);
        snprintf(b3, sizeof(b3), "%.0f", e->h);
        snprintf(b4, sizeof(b4), "%.0f", e->f);
        if (e->reached_goal) snprintf(b5, sizeof(b5), "GOAL! Optimal");
        else if (e->new_neighbors == 0) snprintf(b5, sizeof(b5), "Buntu (0 baru)");
        else snprintf(b5, sizeof(b5), "+%d Open Set", e->new_neighbors);

        ui_text(fonts->mono, b0, cx[0], ry + 5, 16.0f, COL_MUTED);
        ui_text(fonts->mono, b1, cx[1], ry + 5, 16.0f, rc);
        ui_text(fonts->mono, b2, cx[2], ry + 5, 16.0f, rc);
        ui_text(fonts->mono, b3, cx[3], ry + 5, 16.0f, rc);
        ui_text(fonts->bold, b4, cx[4], ry + 5, 16.5f, e->reached_goal ? COL_EMERALD : COL_GOLD);
        ui_text(fonts->regular, b5, cx[5], ry + 5, 15.5f, rc);
    }

    float leg_y = trace_card.y + trace_card.height - 34.0f;
    DrawRectangle((int)trace_card.x + 14, (int)leg_y + 3, 15, 15, COL_OPEN_BD);
    ui_text(fonts->regular, "Open Set", trace_card.x + 35, leg_y + 1, 15.5f, COL_MUTED);
    DrawRectangle((int)trace_card.x + 132, (int)leg_y + 3, 15, 15, COL_CLOSED_BD);
    ui_text(fonts->regular, "Closed", trace_card.x + 153, leg_y + 1, 15.5f, COL_MUTED);
    DrawRectangle((int)trace_card.x + 230, (int)leg_y + 3, 15, 15, COL_PATH_BD);
    ui_text(fonts->regular, "Rute Optimal", trace_card.x + 251, leg_y + 1, 15.5f, COL_MUTED);
    DrawRectangle((int)trace_card.x + 374, (int)leg_y + 3, 15, 15, COL_REEF_HI);
    ui_text(fonts->regular, "Karang (#)", trace_card.x + 395, leg_y + 1, 15.5f, COL_MUTED);
}
