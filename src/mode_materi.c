#include "mode_materi.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

static void calc_grid_layout(Rectangle bounds, int rows, int cols,
                             float *ox, float *oy, float *cs, float *gap) {
    float g = (cols >= 9) ? 4.0f : 6.0f;
    float cw = (bounds.width - g * (float)(cols - 1)) / (float)cols;
    float ch = (bounds.height - g * (float)(rows - 1)) / (float)rows;
    float s = (cw < ch) ? cw : ch;
    float tw = s * (float)cols + g * (float)(cols - 1);
    float th = s * (float)rows + g * (float)(rows - 1);
    *ox = bounds.x + (bounds.width - tw) * 0.5f;
    *oy = bounds.y + (bounds.height - th) * 0.5f;
    *cs = s;
    *gap = g;
}

static Vector2 cell_center(float ox, float oy, float cs, float gap, int r, int c) {
    return (Vector2){
        ox + (float)c * (cs + gap) + cs * 0.5f,
        oy + (float)r * (cs + gap) + cs * 0.5f
    };
}

static Rectangle cell_rect(float ox, float oy, float cs, float gap, int r, int c) {
    return (Rectangle){
        ox + (float)c * (cs + gap),
        oy + (float)r * (cs + gap),
        cs,
        cs
    };
}

static void s3_recompute(MateriModeState *m) {
    GridMap gm = map_scenario_6x6(2); // Skenario 3: Jebakan Greedy 6x6
    bool diag = (m->s3_mode == 2);
    float w = (m->s3_mode == 1) ? 2.5f : 1.0f;
    search_init(&m->s3_st, &gm, ALG_ASTAR, diag, w);
    search_run_all(&m->s3_st);
    search_init(&m->s3_opt, &gm, ALG_ASTAR, diag, 1.0f);
    search_run_all(&m->s3_opt);
    m->s3_ship = 0.0f;
}

static void s4_reset(MateriModeState *m) {
    GridMap gm = map_bahan_5x6();
    search_init(&m->s4_st, &gm, ALG_ASTAR, false, 1.0f);
    m->s4_playing = false;
    m->s4_accum = 0.0f;
    m->s4_ship = 0.0f;
}

void mode_materi_init(MateriModeState *m) {
    memset(m, 0, sizeof(*m));
    m->slide = 0;

    // Slide 1: Peta LKPD 4x4 (hanya tampilan medan dasar)
    GridMap gm4 = map_lkpd_4x4();
    search_init(&m->s1_grid, &gm4, ALG_ASTAR, false, 1.0f);
    m->s1_grid.in_open[gm4.start.r][gm4.start.c] = false;
    m->s1_sel = (GridPos){ 1, 1 };
    m->s1_diag = false;

    // Slide 2: Peta LKPD 4x4 dengan g_score optimal ke seluruh petak terjangkau
    search_init(&m->s2_astar, &gm4, ALG_DIJKSTRA, false, 1.0f);
    search_run_all(&m->s2_astar);
    // Kosongkan status visual open/closed agar overlay kustom fokus pada petak terpilih
    memset(m->s2_astar.in_open, 0, sizeof(m->s2_astar.in_open));
    memset(m->s2_astar.in_closed, 0, sizeof(m->s2_astar.in_closed));
    m->s2_astar.found = false;
    m->s2_sel = (GridPos){ 1, 1 };

    // Slide 3: Uji Admissible
    m->s3_mode = 0;
    s3_recompute(m);

    // Slide 4: Alur Open/Closed pada Peta Bahan Bacaan 5x6
    s4_reset(m);
    // Ekspansi 2 langkah awal agar Open Set dan Closed Set langsung terlihat jelas
    search_step(&m->s4_st);
    search_step(&m->s4_st);
}

// ============================================================================
// SLIDE 1: KONSEP PATHFINDING & REPRESENTASI GRID 2D
// ============================================================================
static void draw_slide_1(MateriModeState *m, const UIFonts *fonts,
                         Rectangle left_r, Rectangle right_r, float t) {
    ui_draw_card(left_r, COL_PANEL, COL_PANEL_BD);
    ui_text(fonts->bold, "INSPEKTOR GRID 2D (KLIK PETAK)", left_r.x + 16, left_r.y + 12, 18.5f, COL_GOLD);

    float tbw = 132.0f;
    Rectangle b4 = { left_r.x + left_r.width - 2.0f * tbw - 22.0f, left_r.y + 8.0f, tbw, 32.0f };
    Rectangle b8 = { left_r.x + left_r.width - tbw - 14.0f, left_r.y + 8.0f, tbw, 32.0f };
    if (ui_button(fonts->bold, b4, "4-Arah", !m->s1_diag, COL_EMERALD)) m->s1_diag = false;
    if (ui_button(fonts->bold, b8, "8-Arah", m->s1_diag, COL_SKY))     m->s1_diag = true;

    Rectangle gbounds = { left_r.x + 18, left_r.y + 48, left_r.width - 36, left_r.height - 148 };
    GridRenderOpts ro = {
        .show_ghf = false, .show_coords = true, .highlight_best = false,
        .interactive_open = false, .ship_progress = 0.0f, .show_ship = false
    };
    GridPos hov = { -1, -1 };
    if (ui_draw_grid(fonts, &m->s1_grid, gbounds, t, &ro, &hov)) {
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            m->s1_sel = hov;
        }
    }

    // Gambar overlay petak terpilih & tetangga valid
    float ox, oy, cs, gap;
    int rows = m->s1_grid.map.rows;
    int cols = m->s1_grid.map.cols;
    calc_grid_layout(gbounds, rows, cols, &ox, &oy, &cs, &gap);

    GridPos sel = m->s1_sel;
    Rectangle sel_rc = cell_rect(ox, oy, cs, gap, sel.r, sel.c);
    DrawRectangleLinesEx(sel_rc, 3.2f, COL_GOLD);

    static const int dr[8] = { -1, 1,  0, 0, -1, -1,  1, 1 };
    static const int dc[8] = {  0, 0, -1, 1, -1,  1, -1, 1 };
    int ndirs = m->s1_diag ? 8 : 4;
    int valid_nb = 0;

    if (m->s1_grid.map.tiles[sel.r][sel.c] != TILE_REEF) {
        Vector2 c0 = cell_center(ox, oy, cs, gap, sel.r, sel.c);
        for (int d = 0; d < ndirs; d++) {
            int nr = sel.r + dr[d];
            int nc = sel.c + dc[d];
            if (nr < 0 || nr >= rows || nc < 0 || nc >= cols) continue;
            if (m->s1_grid.map.tiles[nr][nc] == TILE_REEF) continue;
            if (d >= 4) {
                if (m->s1_grid.map.tiles[sel.r + dr[d]][sel.c] == TILE_REEF &&
                    m->s1_grid.map.tiles[sel.r][sel.c + dc[d]] == TILE_REEF) {
                    continue;
                }
            }
            valid_nb++;
            Rectangle nrc = cell_rect(ox, oy, cs, gap, nr, nc);
            Color ncol = (d >= 4) ? COL_SKY : COL_EMERALD;
            DrawRectangleRec(nrc, ColorAlpha(ncol, 0.16f));
            DrawRectangleLinesEx(nrc, 2.4f, ncol);
            Vector2 c1 = cell_center(ox, oy, cs, gap, nr, nc);
            DrawLineEx(c0, c1, 2.6f, ColorAlpha(ncol, 0.80f));
            DrawCircleV(c1, 4.5f, ncol);
        }
    }

    Rectangle insp = { left_r.x + 14, left_r.y + left_r.height - 90, left_r.width - 28, 76 };
    ui_draw_card(insp, COL_PANEL_DARK, COL_PANEL_BD);
    int st_tile = m->s1_grid.map.tiles[sel.r][sel.c];
    char line1[128], line2[140];
    if (st_tile == TILE_REEF) {
        snprintf(line1, sizeof(line1), "Petak (%d, %d) : KARANG PENGHALANG (#)  |  Nilai Matriks = 1", sel.r, sel.c);
        snprintf(line2, sizeof(line2), "Status: Tidak dapat dilewati kapal (impassable). Kapal wajib memutar.");
    } else {
        snprintf(line1, sizeof(line1), "Petak (%d, %d) : LAUT TENANG (.)  |  Nilai Matriks = 0 (Biaya = 1)", sel.r, sel.c);
        snprintf(line2, sizeof(line2), "Tetangga valid (%s): %d petak bebas karang yang dapat dilangkahi.",
                 m->s1_diag ? "8-Arah" : "4-Arah", valid_nb);
    }
    ui_text(fonts->bold, line1, insp.x + 12, insp.y + 12, 16.5f, st_tile == TILE_REEF ? COL_RED : COL_GOLD);
    ui_text(fonts->regular, line2, insp.x + 12, insp.y + 42, 15.8f, COL_TEXT);

    // Panel Kanan: Penjelasan Konsep & Legenda Grid 2D
    float h1 = floorf((right_r.height - 14.0f) * 0.40f);
    Rectangle c1 = { right_r.x, right_r.y, right_r.width, h1 };
    Rectangle c2 = { right_r.x, right_r.y + h1 + 14.0f, right_r.width, right_r.height - h1 - 14.0f };

    ui_draw_card(c1, COL_PANEL, COL_GOLD);
    ui_text(fonts->bold, "1. MENGAPA BUTUH ALGORITMA A* (A-STAR)?", c1.x + 16, c1.y + 12, 19.5f, COL_GOLD);
    ui_text_wrapped(fonts->regular,
                    "Dalam pengembangan gim dan sistem navigasi, karakter (NPC/kapal) harus menemukan rute terpendek menuju tujuan melewati rintangan tanpa menabrak tembok maupun memeriksa seluruh peta secara membabi buta.\n"
                    "Algoritma A* (Hart, Nilsson, & Raphael, 1968) menggabungkan perhitungan biaya tempuh nyata dengan estimasi cerdas arah tujuan sehingga pencarian berlangsung fokus sekaligus dijamin optimal.",
                    (Rectangle){ c1.x + 16, c1.y + 44, c1.width - 32, c1.height - 54 },
                    16.2f, 22.0f, COL_TEXT);

    ui_draw_card(c2, COL_PANEL, COL_PANEL_BD);
    ui_text(fonts->bold, "2. PEMODELAN DUNIA KE MATRIKS GRID 2D (BARIS, KOLOM)", c2.x + 16, c2.y + 12, 19.0f, COL_EMERALD);

    float row_top = c2.y + 46.0f;
    float row_h = (c2.height - 56.0f) / 4.0f;
    const char *ltitles[4] = {
        "Start (S) & Goal (G)  -  Koordinat (baris, kolom)",
        "Laut Tenang (Nilai 0)  -  Biaya Langkah = 1",
        "Pulau Karang / Tembok (#, Nilai 1)  -  Terhalang",
        "Arus Badai / Lumpur (~3, Nilai 2)  -  Biaya Langkah = 3"
    };
    const char *ldescs[4] = {
        "Indeks baris (r) dari atas ke bawah, indeks kolom (c) dari kiri ke kanan.",
        "Petak terbuka yang bebas dilalui kapal dengan biaya perpindahan standar 1.",
        "Rintangan mutlak (impassable) yang tidak boleh dimasukkan ke antrean rute.",
        "Medan berat (Pengayaan): tetap bisa dilalui, tetapi memakan biaya 3x lipat."
    };

    for (int i = 0; i < 4; i++) {
        float ry = row_top + (float)i * row_h;
        Rectangle row_box = { c2.x + 14, ry, c2.width - 28, row_h - 6.0f };
        DrawRectangleRec(row_box, COL_PANEL_DARK);
        DrawRectangleLinesEx(row_box, 1.2f, COL_PANEL_BD);

        float sw = (row_box.height - 12.0f < 44.0f) ? (row_box.height - 12.0f) : 44.0f;
        Rectangle tile_r = { row_box.x + 10.0f, row_box.y + (row_box.height - sw) * 0.5f, sw, sw };
        if (i == 0) {
            DrawRectangleRec(tile_r, COL_WATER);
            DrawRectangleLinesEx(tile_r, 1.5f, COL_GOLD);
            ui_draw_star((Vector2){ tile_r.x + sw * 0.5f, tile_r.y + sw * 0.5f },
                         sw * 0.32f, sw * 0.14f, COL_GOLD, (Color){180, 83, 9, 255}, 0.0f);
        } else if (i == 1) {
            DrawRectangleRec(tile_r, COL_WATER);
            DrawRectangleLinesEx(tile_r, 1.5f, COL_EMERALD);
            ui_text_centered(fonts->mono, "1", tile_r, 17.0f, COL_EMERALD);
        } else if (i == 2) {
            ui_draw_reef_tile(tile_r);
        } else {
            ui_draw_storm_tile(tile_r, t);
        }

        float tx = tile_r.x + sw + 14.0f;
        float ty = row_box.y + (row_box.height - 42.0f) * 0.5f;
        ui_text(fonts->bold, ltitles[i], tx, ty, 16.5f, COL_TEXT);
        ui_text(fonts->regular, ldescs[i], tx, ty + 22.0f, 15.2f, COL_MUTED);
    }
}

// ============================================================================
// SLIDE 2: FUNGSI EVALUASI INTI f(n) = g(n) + h(n)
// ============================================================================
static void draw_slide_2(MateriModeState *m, const UIFonts *fonts,
                         Rectangle left_r, Rectangle right_r, float t) {
    ui_draw_card(left_r, COL_PANEL, COL_PANEL_BD);
    ui_text(fonts->bold, "BEDAH HITUNGAN f(n): KLIK PETAK LAUT!", left_r.x + 16, left_r.y + 12, 18.5f, COL_GOLD);

    Rectangle gbounds = { left_r.x + 18, left_r.y + 44, left_r.width - 36, left_r.height - 178 };
    GridRenderOpts ro = {
        .show_ghf = false, .show_coords = true, .highlight_best = false,
        .interactive_open = false, .ship_progress = 0.0f, .show_ship = false
    };
    GridPos hov = { -1, -1 };
    if (ui_draw_grid(fonts, &m->s2_astar, gbounds, t, &ro, &hov)) {
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
            m->s2_astar.map.tiles[hov.r][hov.c] != TILE_REEF) {
            m->s2_sel = hov;
        }
    }

    float ox, oy, cs, gap;
    calc_grid_layout(gbounds, m->s2_astar.map.rows, m->s2_astar.map.cols, &ox, &oy, &cs, &gap);

    GridPos sel = m->s2_sel;
    GridPos goal = m->s2_astar.map.goal;
    GridPos start = m->s2_astar.map.start;

    // 1. Gambar jejak biaya nyata g(n) dari Start ke sel (Hijau Zamrud)
    GridPos cur = sel;
    int guard = 0;
    while (!(cur.r == start.r && cur.c == start.c) && m->s2_astar.has_parent[cur.r][cur.c] && guard < 32) {
        GridPos p = m->s2_astar.came_from[cur.r][cur.c];
        Rectangle crc = cell_rect(ox, oy, cs, gap, cur.r, cur.c);
        DrawRectangleRec(crc, ColorAlpha(COL_EMERALD, 0.20f));
        DrawRectangleLinesEx(crc, 2.4f, COL_EMERALD);
        Vector2 v1 = cell_center(ox, oy, cs, gap, p.r, p.c);
        Vector2 v2 = cell_center(ox, oy, cs, gap, cur.r, cur.c);
        DrawLineEx(v1, v2, 4.0f, COL_EMERALD);
        DrawCircleV(v2, 4.5f, COL_EMERALD);
        cur = p;
        guard++;
    }

    // 2. Gambar proyeksi jarak Manhattan h(n) dari sel ke Goal (Biru Langit)
    Vector2 vsel  = cell_center(ox, oy, cs, gap, sel.r, sel.c);
    Vector2 vturn = cell_center(ox, oy, cs, gap, sel.r, goal.c);
    Vector2 vgoal = cell_center(ox, oy, cs, gap, goal.r, goal.c);
    DrawLineEx(vsel, vturn, 3.2f, ColorAlpha(COL_SKY, 0.90f));
    DrawLineEx(vturn, vgoal, 3.2f, ColorAlpha(COL_SKY, 0.90f));
    DrawCircleV(vturn, 4.2f, COL_SKY);

    Rectangle sel_rc = cell_rect(ox, oy, cs, gap, sel.r, sel.c);
    DrawRectangleLinesEx(sel_rc, 3.5f, COL_GOLD);

    float gv = m->s2_astar.g_score[sel.r][sel.c];
    int dr = (sel.r > goal.r) ? (sel.r - goal.r) : (goal.r - sel.r);
    int dc = (sel.c > goal.c) ? (sel.c - goal.c) : (goal.c - sel.c);
    float hv = (float)(dr + dc);
    float fv = gv + hv;

    Rectangle calc = { left_r.x + 14, left_r.y + left_r.height - 124, left_r.width - 28, 110 };
    ui_draw_card(calc, COL_PANEL_DARK, COL_GOLD);

    char b1[96], b2[112], b3[112], b4[112];
    snprintf(b1, sizeof(b1), "Evaluasi Petak n = (%d, %d)   [Start=(0,0) -> Goal=(3,3)]", sel.r, sel.c);
    snprintf(b2, sizeof(b2), "g(%d,%d) = %.0f   (biaya nyata rute hijau dari Start)", sel.r, sel.c, gv);
    snprintf(b3, sizeof(b3), "h(%d,%d) = |%d-3| + |%d-3| = %d + %d = %.0f   (garis biru ke Goal)",
             sel.r, sel.c, sel.r, sel.c, dr, dc, hv);
    snprintf(b4, sizeof(b4), "f(%d,%d) = g + h = %.0f + %.0f = %.0f", sel.r, sel.c, gv, hv, fv);

    ui_text(fonts->bold, b1, calc.x + 12, calc.y + 8, 16.5f, COL_TEXT);
    ui_text(fonts->mono, b2, calc.x + 12, calc.y + 33, 15.5f, COL_EMERALD);
    ui_text(fonts->mono, b3, calc.x + 12, calc.y + 57, 15.5f, COL_SKY);
    ui_text(fonts->mono, b4, calc.x + 12, calc.y + 82, 17.0f, COL_GOLD);

    // Panel Kanan: Rumus Besar & 3 Komponen
    Rectangle hero = { right_r.x, right_r.y, right_r.width, 106.0f };
    ui_draw_card(hero, COL_PANEL, COL_GOLD);
    ui_text_centered(fonts->bold, "FUNGSI EVALUASI INTI ALGORITMA A*",
                     (Rectangle){ hero.x, hero.y + 8, hero.width, 24 }, 17.0f, COL_MUTED);
    Rectangle fbox = { hero.x + 18, hero.y + 36, hero.width - 36, 58 };
    DrawRectangleRec(fbox, COL_PANEL_DARK);
    DrawRectangleLinesEx(fbox, 1.8f, COL_GOLD);
    ui_text_centered(fonts->mono, "f(n)  =  g(n)  +  h(n)", fbox, 27.0f, COL_GOLD);

    float rem_y = right_r.y + 118.0f;
    float rem_h = right_r.height - 118.0f;
    float ch = (rem_h - 24.0f) / 3.0f;

    const char *ctitles[3] = {
        "g(n)  -  Biaya Nyata dari Start (Actual Cost)",
        "h(n)  -  Estimasi Jarak ke Goal (Heuristic Cost)",
        "f(n)  -  Skor Prioritas Total (Total Estimated Cost)"
    };
    const char *cdescs[3] = {
        "Akumulasi biaya langkah sesungguhnya yang sudah ditempuh kapal dari titik Start menuju petak n (dihitung dengan g[curr] + biaya_petak).",
        "Perkiraan cerdas sisa jarak dari petak n menuju Bintang (Goal) seolah-olah tanpa penghalang karang. Mengarahkan pencarian agar fokus ke tujuan.",
        "Estimasi total panjang rute dari Start ke Goal jika melalui petak n. Setiap langkah, A* selalu memilih kandidat Open Set dengan f(n) PALING KECIL!"
    };
    Color ccols[3] = { COL_EMERALD, COL_SKY, COL_GOLD };

    for (int i = 0; i < 3; i++) {
        Rectangle cr = { right_r.x, rem_y + (float)i * (ch + 12.0f), right_r.width, ch };
        ui_draw_card(cr, COL_PANEL, ccols[i]);
        Rectangle hdr = { cr.x + 10, cr.y + 10, cr.width - 20, 32 };
        DrawRectangleRec(hdr, ColorAlpha(ccols[i], 0.16f));
        ui_text(fonts->bold, ctitles[i], hdr.x + 10, hdr.y + 6, 17.5f, ccols[i]);
        ui_text_wrapped(fonts->regular, cdescs[i],
                        (Rectangle){ cr.x + 14, cr.y + 50, cr.width - 28, cr.height - 58 },
                        16.0f, 21.5f, COL_TEXT);
    }
}

// ============================================================================
// SLIDE 3: HEURISTIK MANHATTAN & SYARAT ADMISSIBLE
// ============================================================================
static void draw_slide_3(MateriModeState *m, const UIFonts *fonts,
                         Rectangle left_r, Rectangle right_r, float t, float dt) {
    ui_draw_card(left_r, COL_PANEL, COL_PANEL_BD);
    ui_text(fonts->bold, "SIMULASI SYARAT ADMISSIBLE (PETA 6x6)", left_r.x + 16, left_r.y + 12, 18.5f, COL_GOLD);

    float bw = (left_r.width - 32.0f - 16.0f) / 3.0f;
    const char *blbls[3] = { "w=1.0 Admissible", "w=2.5 Overestimate", "8-Arah Euclidean" };
    Color bcols[3] = { COL_EMERALD, COL_RED, COL_SKY };
    for (int i = 0; i < 3; i++) {
        Rectangle br = { left_r.x + 16.0f + (float)i * (bw + 8.0f), left_r.y + 40.0f, bw, 35.0f };
        if (ui_button(fonts->bold, br, blbls[i], m->s3_mode == i, bcols[i])) {
            m->s3_mode = i;
            s3_recompute(m);
        }
    }

    if (m->s3_st.found) {
        m->s3_ship += dt * 0.40f;
        if (m->s3_ship > 1.0f) m->s3_ship = 0.0f;
    }

    Rectangle gbounds = { left_r.x + 18, left_r.y + 84, left_r.width - 36, left_r.height - 188 };
    GridRenderOpts ro = {
        .show_ghf = true, .show_coords = false, .highlight_best = false,
        .interactive_open = false, .ship_progress = m->s3_ship, .show_ship = true
    };
    ui_draw_grid(fonts, &m->s3_st, gbounds, t, &ro, NULL);

    bool broken = (m->s3_st.found && m->s3_opt.found &&
                   m->s3_st.final_cost > m->s3_opt.final_cost + 0.05f);
    Color st_col = broken ? COL_RED : COL_EMERALD;
    Rectangle foot = { left_r.x + 14, left_r.y + left_r.height - 96, left_r.width - 28, 82 };
    ui_draw_card(foot, COL_PANEL_DARK, st_col);

    char l1[128], l2[140];
    if (m->s3_mode == 0) {
        snprintf(l1, sizeof(l1), "ADMISSIBLE (h <= h*)  |  Biaya Rute = %.0f langkah (Optimal = %.0f)",
                 m->s3_st.final_cost, m->s3_opt.final_cost);
        snprintf(l2, sizeof(l2), "Manhattan w=1.0 tidak pernah melebih-lebihkan jarak nyata -> Rute terpendek terjamin!");
    } else if (m->s3_mode == 1) {
        snprintf(l1, sizeof(l1), "OVERESTIMATE (2.5*h > h*)  |  Biaya Rute = %.0f langkah (Optimal = %.0f!)",
                 m->s3_st.final_cost, m->s3_opt.final_cost);
        snprintf(l2, sizeof(l2), "GAGAL OPTIMAL! Heuristik terlalu agresif sehingga kapal terjebak rute +4 langkah lebih jauh.");
    } else {
        snprintf(l1, sizeof(l1), "8-ARAH EUCLIDEAN  |  Biaya Rute = %.2f (Optimal = %.2f)",
                 m->s3_st.final_cost, m->s3_opt.final_cost);
        snprintf(l2, sizeof(l2), "Saat gerak diagonal diizinkan, garis lurus Euclidean menjaga syarat h(n) <= h*(n).");
    }
    ui_text(fonts->bold, l1, foot.x + 12, foot.y + 12, 16.5f, st_col);
    ui_text(fonts->regular, l2, foot.x + 12, foot.y + 42, 15.5f, COL_TEXT);

    // Panel Kanan: Rumus Heuristik & Konsep Admissible
    float h1 = floorf((right_r.height - 14.0f) * 0.45f);
    Rectangle c1 = { right_r.x, right_r.y, right_r.width, h1 };
    Rectangle c2 = { right_r.x, right_r.y + h1 + 14.0f, right_r.width, right_r.height - h1 - 14.0f };

    ui_draw_card(c1, COL_PANEL, COL_SKY);
    ui_text(fonts->bold, "1. MEMILIH FUNGSI HEURISTIK SESUAI ARAH GERAK", c1.x + 16, c1.y + 12, 19.0f, COL_SKY);

    float sub_h = (c1.height - 62.0f) * 0.5f;
    Rectangle sb1 = { c1.x + 14, c1.y + 44, c1.width - 28, sub_h - 4.0f };
    Rectangle sb2 = { c1.x + 14, c1.y + 44 + sub_h + 4.0f, c1.width - 28, sub_h - 4.0f };
    ui_draw_card(sb1, COL_PANEL_DARK, COL_PANEL_BD);
    ui_draw_card(sb2, COL_PANEL_DARK, COL_PANEL_BD);

    ui_text(fonts->bold, "Gerak 4-Arah Orthogonal -> Manhattan Distance", sb1.x + 12, sb1.y + 8, 16.5f, COL_EMERALD);
    ui_text(fonts->mono, "h(n) = |r_n - r_goal| + |c_n - c_goal|", sb1.x + 12, sb1.y + 34, 16.5f, COL_GOLD);

    ui_text(fonts->bold, "Gerak 8-Arah Diagonal -> Euclidean Distance", sb2.x + 12, sb2.y + 8, 16.5f, COL_SKY);
    ui_text(fonts->mono, "h(n) = sqrt((r_n - r_goal)^2 + (c_n - c_goal)^2)", sb2.x + 12, sb2.y + 34, 16.2f, COL_GOLD);

    ui_draw_card(c2, COL_PANEL, COL_EMERALD);
    ui_text(fonts->bold, "2. SYARAT EMAS ADMISSIBLE: JAMINAN OPTIMALITAS", c2.x + 16, c2.y + 12, 19.0f, COL_EMERALD);

    Rectangle abox = { c2.x + 16, c2.y + 44, c2.width - 32, 44 };
    DrawRectangleRec(abox, COL_PANEL_DARK);
    DrawRectangleLinesEx(abox, 1.6f, COL_EMERALD);
    ui_text_centered(fonts->mono, "0  <=  h(n)  <=  h*(n)    (Tidak Pernah Overestimate)", abox, 17.5f, COL_EMERALD);

    ui_text_wrapped(fonts->regular,
                    "Misalkan h*(n) adalah biaya rute terpendek sebenarnya dari petak n ke Goal.\n"
                    "- Heuristik disebut ADMISSIBLE jika estimasi h(n) tidak pernah melebihi h*(n). Karena kapal tidak mungkin melangkah lebih pendek daripada jarak bebas rintangan (biaya minimum >= 1), Manhattan 4-arah selalu admissible.\n"
                    "- Selama h(n) admissible, A* 100% DIJAMIN menemukan rute paling optimal! Sebaliknya jika h(n) > h*(n) (overestimate, misal dikali bobot w > 1), A* dapat berhenti dini pada jalur yang lebih panjang.",
                    (Rectangle){ c2.x + 16, c2.y + 98, c2.width - 32, c2.height - 108 },
                    15.8f, 21.5f, COL_TEXT);
}

// ============================================================================
// SLIDE 4: ALUR KERJA A*: OPEN SET, CLOSED SET, & CAME_FROM
// ============================================================================
static void draw_slide_4(MateriModeState *m, const UIFonts *fonts,
                         Rectangle left_r, Rectangle right_r, float t, float dt) {
    ui_draw_card(left_r, COL_PANEL, COL_PANEL_BD);
    ui_text(fonts->bold, "ALUR KERJA A* (PETA BAHAN BACAAN 5x6)", left_r.x + 16, left_r.y + 12, 18.5f, COL_GOLD);

    float bw = (left_r.width - 32.0f - 24.0f) / 4.0f;
    Rectangle b_play = { left_r.x + 16.0f, left_r.y + 40.0f, bw, 35.0f };
    Rectangle b_step = { left_r.x + 16.0f + (bw + 8.0f), left_r.y + 40.0f, bw, 35.0f };
    Rectangle b_end  = { left_r.x + 16.0f + 2.0f * (bw + 8.0f), left_r.y + 40.0f, bw, 35.0f };
    Rectangle b_rst  = { left_r.x + 16.0f + 3.0f * (bw + 8.0f), left_r.y + 40.0f, bw, 35.0f };

    if (ui_button(fonts->bold, b_play, m->s4_playing ? "Pause (Spc)" : "Play (Spc)", m->s4_playing, COL_EMERALD) ||
        IsKeyPressed(KEY_SPACE)) {
        if (m->s4_st.finished) s4_reset(m);
        m->s4_playing = !m->s4_playing;
    }
    if (ui_button(fonts->bold, b_step, "Step +1", false, COL_GOLD)) {
        m->s4_playing = false;
        search_step(&m->s4_st);
    }
    if (ui_button(fonts->bold, b_end, "Selesai", false, COL_SKY)) {
        m->s4_playing = false;
        search_run_all(&m->s4_st);
    }
    if (ui_button(fonts->bold, b_rst, "Reset (R)", false, COL_AMBER) || IsKeyPressed(KEY_R)) {
        s4_reset(m);
    }

    if (m->s4_playing) {
        m->s4_accum += dt * 2.2f;
        while (m->s4_accum >= 1.0f) {
            m->s4_accum -= 1.0f;
            if (!search_step(&m->s4_st)) {
                m->s4_playing = false;
                break;
            }
        }
    }
    if (m->s4_st.found) {
        m->s4_ship += dt * 0.42f;
        if (m->s4_ship > 1.0f) m->s4_ship = 0.0f;
    }

    Rectangle gbounds = { left_r.x + 18, left_r.y + 84, left_r.width - 36, left_r.height - 188 };
    GridRenderOpts ro = {
        .show_ghf = true, .show_coords = false, .highlight_best = true,
        .hint_cell = (GridPos){ -1, -1 }, .interactive_open = false,
        .ship_progress = m->s4_ship, .show_ship = true
    };
    GridPos best_open = { -1, -1 };
    if (!m->s4_st.finished && search_get_best_open(&m->s4_st, &best_open)) {
        ro.hint_cell = best_open;
    } else {
        ro.highlight_best = false;
    }
    ui_draw_grid(fonts, &m->s4_st, gbounds, t, &ro, NULL);

    // Gambar garis jejak induk came_from tipis di atas petak
    float ox, oy, cs, gap;
    calc_grid_layout(gbounds, m->s4_st.map.rows, m->s4_st.map.cols, &ox, &oy, &cs, &gap);
    for (int r = 0; r < m->s4_st.map.rows; r++) {
        for (int c = 0; c < m->s4_st.map.cols; c++) {
            if (m->s4_st.has_parent[r][c]) {
                GridPos p = m->s4_st.came_from[r][c];
                Vector2 v1 = cell_center(ox, oy, cs, gap, p.r, p.c);
                Vector2 v2 = cell_center(ox, oy, cs, gap, r, c);
                DrawLineEx(v1, v2, 1.8f, ColorAlpha(WHITE, 0.24f));
            }
        }
    }

    int open_cnt = 0;
    for (int r = 0; r < m->s4_st.map.rows; r++) {
        for (int c = 0; c < m->s4_st.map.cols; c++) {
            if (m->s4_st.in_open[r][c] && !m->s4_st.in_closed[r][c]) open_cnt++;
        }
    }

    Rectangle narr = { left_r.x + 14, left_r.y + left_r.height - 96, left_r.width - 28, 82 };
    ui_draw_card(narr, COL_PANEL_DARK, m->s4_st.found ? COL_EMERALD : COL_GOLD);
    char n1[128], n2[150];
    if (m->s4_st.found) {
        snprintf(n1, sizeof(n1), "GOAL (2,5) TERCAPAI!  |  Closed: %d node  |  Rute Optimal: %.0f langkah",
                 m->s4_st.expanded_count, m->s4_st.final_cost);
        snprintf(n2, sizeof(n2), "Jejak came_from ditelusuri mundur Goal -> Start lalu di-reverse menjadi jalur hijau.");
    } else if (m->s4_st.has_last_popped) {
        GridPos lp = m->s4_st.last_popped;
        snprintf(n1, sizeof(n1), "Langkah #%d: Pop (%d,%d) f=%.0f  |  Open Set: %d  |  Closed Set: %d",
                 m->s4_st.expanded_count, lp.r, lp.c, m->s4_st.f_score[lp.r][lp.c],
                 open_cnt, m->s4_st.expanded_count);
        snprintf(n2, sizeof(n2), "Kotak berkedip emas (%d,%d) memiliki f(n) terkecil berikutnya di Open Set.",
                 best_open.r, best_open.c);
    } else {
        snprintf(n1, sizeof(n1), "Inisialisasi: Start (2,0) masuk Open Set dengan g=0, h=5, f=5.");
        snprintf(n2, sizeof(n2), "Klik 'Step +1' atau 'Play (Spc)' untuk melihat proses ekspansi node demi node.");
    }
    ui_text(fonts->bold, n1, narr.x + 12, narr.y + 12, 16.2f, m->s4_st.found ? COL_EMERALD : COL_GOLD);
    ui_text(fonts->regular, n2, narr.x + 12, narr.y + 42, 15.5f, COL_TEXT);

    // Panel Kanan: 4 Tahap Struktur Data & Alur Algoritma A*
    float ch = (right_r.height - 30.0f) / 4.0f;
    const char *stitles[4] = {
        "1. OPEN SET (Min-Heap / Antrean Prioritas Kandidat)",
        "2. POP f(n) TERKECIL & CLOSED SET (Mencegah Loop)",
        "3. RELAXATION TETANGGA (tentative_g < g_score[nxt])",
        "4. REKONSTRUKSI RUTE (came_from + reverse) & BUNTU"
    };
    const char *sdescs[4] = {
        "Menyimpan petak yang sudah ditemukan namun belum diekspansi (kotak EMAS). Struktur Min-Heap (heapq) mengambil nilai f(n) terkecil secara instan.",
        "Kandidat f(n) terkecil (tie-break h lebih kecil) diambil sebagai curr. Jika bukan Goal, curr dipindah ke Closed Set (ABU-ABU) agar tidak dievaluasi ulang.",
        "Untuk tiap tetangga valid yang belum di Closed Set, hitung tentative_g = g[curr] + biaya. Jika lebih kecil, catat came_from[nxt] = curr dan masukkan ke Open Set.",
        "Saat curr == Goal, lacak mundur came_from dari Goal ke Start lalu balik urutannya (.reverse()). Jika Open Set kosong lebih dulu, kembalikan None dengan aman."
    };
    Color scols[4] = { COL_OPEN_BD, COL_SKY, COL_GOLD, COL_EMERALD };

    for (int i = 0; i < 4; i++) {
        Rectangle sr = { right_r.x, right_r.y + (float)i * (ch + 10.0f), right_r.width, ch };
        ui_draw_card(sr, COL_PANEL, scols[i]);
        ui_text(fonts->bold, stitles[i], sr.x + 14, sr.y + 10, 17.5f, scols[i]);
        ui_text_wrapped(fonts->regular, sdescs[i],
                        (Rectangle){ sr.x + 14, sr.y + 38, sr.width - 28, sr.height - 44 },
                        15.6f, 20.8f, COL_TEXT);
    }
}

// ============================================================================
// SLIDE 5: PERBANDINGAN A* VS DIJKSTRA VS GREEDY & JEMBATAN PRAKTIK
// ============================================================================
static MateriNavAction draw_slide_5(const UIFonts *fonts,
                                    Rectangle left_r, Rectangle right_r) {
    MateriNavAction nav = MATERI_NAV_NONE;

    // Panel Kiri: Tabel Perbandingan & Grafik Bar Hasil Eksperimen Modul Ajar
    ui_draw_card(left_r, COL_PANEL, COL_PANEL_BD);
    ui_text(fonts->bold, "KOMPARASI: A* vs DIJKSTRA vs GREEDY", left_r.x + 16, left_r.y + 12, 19.0f, COL_GOLD);

    float tx = left_r.x + 14.0f;
    float tw = left_r.width - 28.0f;
    float ty = left_r.y + 44.0f;
    float rh = 44.0f;

    DrawRectangle((int)tx, (int)ty, (int)tw, 34, COL_PANEL_DARK);
    DrawRectangleLinesEx((Rectangle){ tx, ty, tw, 34 }, 1.2f, COL_PANEL_BD);

    float c0 = tx + 10.0f;
    float c1 = tx + tw * 0.27f;
    float c2 = tx + tw * 0.49f;
    float c3 = tx + tw * 0.67f;
    ui_text(fonts->bold, "Algoritma", c0, ty + 8, 15.5f, COL_GOLD);
    ui_text(fonts->bold, "Rumus", c1, ty + 8, 15.5f, COL_GOLD);
    ui_text(fonts->bold, "Optimal?", c2, ty + 8, 15.5f, COL_GOLD);
    ui_text(fonts->bold, "Karakteristik", c3, ty + 8, 15.5f, COL_GOLD);

    const char *alg_n[3] = { "Dijkstra", "Greedy Best", "A* (A-Star)" };
    const char *alg_f[3] = { "f = g (h=0)", "f = h (g=0)", "f = g + h" };
    const char *alg_o[3] = { "Ya (100%)", "TIDAK!", "Ya (h<=h*)" };
    const char *alg_k[3] = { "Menyebar rata, boros", "Cepat, rawan jebakan", "Fokus & pasti optimal" };
    Color alg_c[3] = { COL_SKY, COL_AMBER, COL_EMERALD };

    for (int i = 0; i < 3; i++) {
        float ry = ty + 34.0f + (float)i * rh;
        Rectangle rbox = { tx, ry, tw, rh };
        DrawRectangleRec(rbox, (i == 2) ? ColorAlpha(COL_EMERALD, 0.12f) : ColorAlpha(WHITE, (i % 2) ? 0.03f : 0.01f));
        DrawRectangleLinesEx(rbox, 1.0f, (i == 2) ? COL_EMERALD : COL_PANEL_BD);
        ui_text(fonts->bold, alg_n[i], c0, ry + 13, 16.0f, alg_c[i]);
        ui_text(fonts->mono, alg_f[i], c1, ry + 13, 15.5f, COL_TEXT);
        ui_text(fonts->bold, alg_o[i], c2, ry + 13, 15.5f, (i == 1) ? COL_RED : COL_EMERALD);
        ui_text(fonts->regular, alg_k[i], c3, ry + 13, 15.0f, COL_TEXT);
    }

    float by = ty + 34.0f + 3.0f * rh + 18.0f;
    ui_text(fonts->bold, "BUKTI EKSPERIMEN PETA MODUL AJAR:", tx + 2, by, 17.5f, COL_EMERALD);
    by += 28.0f;

    float bh = (left_r.y + left_r.height - by - 14.0f - 16.0f) / 3.0f;
    const char *b_titles[3] = {
        "Laut Terbuka 6x6 (Sama-sama Optimal 10 Langkah) -> Hemat 69.4%!",
        "Karang C-Wall 5x6 (Sama-sama Optimal 9 Langkah) -> Hemat 44.0%!",
        "Jebakan Greedy 6x6 (Uji Kualitas Rute Terpendek)"
    };
    const char *b_l1[3] = { "A* (11 node)", "A* (14 node)", "A* (10 langkah)" };
    const char *b_l2[3] = { "Dijkstra (36 node)", "Dijkstra (25 node)", "Greedy (14 langkah!)" };
    float b_v1[3] = { 11.0f / 36.0f, 14.0f / 25.0f, 10.0f / 14.0f };
    float b_v2[3] = { 1.0f, 1.0f, 1.0f };
    Color b_c2[3] = { COL_SKY, COL_SKY, COL_RED };

    for (int i = 0; i < 3; i++) {
        Rectangle br = { tx, by + (float)i * (bh + 8.0f), tw, bh };
        ui_draw_card(br, COL_PANEL_DARK, COL_PANEL_BD);
        ui_text(fonts->bold, b_titles[i], br.x + 10, br.y + 6, 15.2f, COL_TEXT);

        float lbl_w = 166.0f;
        float max_bw = br.width - lbl_w - 26.0f;
        float y1 = br.y + 28.0f;
        float y2 = br.y + 49.0f;
        if (bh > 80.0f) {
            y1 = br.y + 32.0f;
            y2 = br.y + 58.0f;
        }
        ui_text(fonts->bold, b_l1[i], br.x + 10, y1, 14.8f, COL_EMERALD);
        DrawRectangle((int)(br.x + lbl_w), (int)y1 + 2, (int)(max_bw * b_v1[i]), 14, COL_EMERALD);

        ui_text(fonts->regular, b_l2[i], br.x + 10, y2, 14.8f, b_c2[i]);
        DrawRectangle((int)(br.x + lbl_w), (int)y2 + 2, (int)(max_bw * b_v2[i]), 14, b_c2[i]);
    }

    // Panel Kanan: Jembatan Menuju 3 Mode Praktik Sailor Star
    Rectangle hdr = { right_r.x, right_r.y, right_r.width, 58.0f };
    ui_draw_card(hdr, COL_PANEL, COL_GOLD);
    ui_text_centered_fit(fonts->bold, "SIAP PRAKTIK? PILIH LABORATORIUM INTERAKTIF SAILOR STAR",
                         hdr, 19.0f, COL_GOLD);

    float py = right_r.y + 70.0f;
    float ph = (right_r.height - 70.0f - 24.0f) / 3.0f;

    const char *ptitles[3] = {
        "LAB 1: MANUAL CPU  (Tombol [2] / Aktivitas LKPD 1)",
        "LAB 2: TRIPLE RACE  (Tombol [3] / Aktivitas LKPD 2)",
        "LAB 3: TERRAIN & ADMISSIBILITY LAB  (Tombol [4] / Pengayaan)"
    };
    const char *pdescs[3] = {
        "Jadilah prosesor A*! Pilih kotak Open Set dengan nilai f(n) = g(n) + h(n) terkecil langkah demi langkah pada Peta LKPD 4x4 & Bahan Bacaan 5x6 lengkap dengan Live Trace Table.",
        "Adu kecepatan ekspansi dan optimalitas rute A* vs Dijkstra vs Greedy Best-First secara serentak pada 5 Skenario Peta 6x6 LKPD, atau lukis rintangan Karang (#) sendiri.",
        "Uji pengaruh medan berat Arus Badai (~3), bandingkan gerak 4-Arah Manhattan vs 8-Arah Euclidean, dan geser bobot heuristik w untuk membuktikan syarat admissible."
    };
    const char *pbtns[3] = {
        "Mulai Manual CPU ->",
        "Buka Triple Race ->",
        "Buka Terrain Lab ->"
    };
    Color pcols[3] = { COL_AMBER, COL_EMERALD, COL_SKY };
    MateriNavAction pacts[3] = { MATERI_NAV_MANUAL, MATERI_NAV_RACE, MATERI_NAV_LAB };

    for (int i = 0; i < 3; i++) {
        Rectangle pr = { right_r.x, py + (float)i * (ph + 12.0f), right_r.width, ph };
        ui_draw_card(pr, COL_PANEL, pcols[i]);
        ui_text(fonts->bold, ptitles[i], pr.x + 16, pr.y + 12, 18.0f, pcols[i]);
        ui_text_wrapped(fonts->regular, pdescs[i],
                        (Rectangle){ pr.x + 16, pr.y + 40, pr.width - 32, pr.height - 88 },
                        15.8f, 21.0f, COL_TEXT);

        Rectangle btn = { pr.x + pr.width - 226.0f, pr.y + pr.height - 44.0f, 210.0f, 34.0f };
        if (ui_button(fonts->bold, btn, pbtns[i], i == 0, pcols[i])) {
            nav = pacts[i];
        }
    }

    return nav;
}

// ============================================================================
// ENTRY POINT RENDER & UPDATE PEMAPARAN MATERI
// ============================================================================
MateriNavAction mode_materi_update_draw(MateriModeState *m, const UIFonts *fonts,
                                        int w, int h, float t, float dt) {
    MateriNavAction nav = MATERI_NAV_NONE;
    float pad = 20.0f;
    float top = 84.0f;

    // Navigasi Keyboard Kiri / Kanan antar bab materi
    if (IsKeyPressed(KEY_LEFT) && m->slide > 0) {
        m->slide--;
    }
    if (IsKeyPressed(KEY_RIGHT) && m->slide < MATERI_SLIDE_COUNT - 1) {
        m->slide++;
    }

    // Baris Tab Sub-Bab Materi (1..5)
    const char *chapters[MATERI_SLIDE_COUNT] = {
        "1. Konsep & Grid 2D",
        "2. Rumus f = g + h",
        "3. Syarat Admissible",
        "4. Open & Closed Set",
        "5. A* vs Dijk vs Greedy"
    };
    float cgap = 10.0f;
    float cw = ((float)w - 2.0f * pad - (float)(MATERI_SLIDE_COUNT - 1) * cgap) / (float)MATERI_SLIDE_COUNT;
    for (int i = 0; i < MATERI_SLIDE_COUNT; i++) {
        Rectangle cr = { pad + (float)i * (cw + cgap), top, cw, 38.0f };
        if (ui_button(fonts->bold, cr, chapters[i], m->slide == i, COL_GOLD)) {
            m->slide = i;
        }
    }

    // Area Konten Utama (Kiri: Visualisasi Interaktif, Kanan: Pemaparan Materi)
    float content_y = top + 48.0f;
    float bot_h = 46.0f;
    float bot_y = (float)h - bot_h - 14.0f;
    float content_h = bot_y - content_y - 12.0f;

    float col_gap = 18.0f;
    float left_w = floorf(((float)w - 2.0f * pad - col_gap) * 0.46f);
    float right_w = (float)w - 2.0f * pad - col_gap - left_w;

    Rectangle left_r  = { pad, content_y, left_w, content_h };
    Rectangle right_r = { pad + left_w + col_gap, content_y, right_w, content_h };

    switch (m->slide) {
        case 0: draw_slide_1(m, fonts, left_r, right_r, t); break;
        case 1: draw_slide_2(m, fonts, left_r, right_r, t); break;
        case 2: draw_slide_3(m, fonts, left_r, right_r, t, dt); break;
        case 3: draw_slide_4(m, fonts, left_r, right_r, t, dt); break;
        case 4: {
            MateriNavAction act = draw_slide_5(fonts, left_r, right_r);
            if (act != MATERI_NAV_NONE) nav = act;
            break;
        }
    }

    // Bar Navigasi Bawah
    Rectangle bot_bar = { pad, bot_y, (float)w - 2.0f * pad, bot_h };
    ui_draw_card(bot_bar, COL_PANEL_DARK, COL_PANEL_BD);

    Rectangle prev_btn = { bot_bar.x + 8.0f, bot_bar.y + 5.0f, 210.0f, bot_h - 10.0f };
    if (m->slide > 0) {
        if (ui_button(fonts->bold, prev_btn, "< Materi Sebelumnya", false, COL_GOLD)) {
            m->slide--;
        }
    } else {
        DrawRectangleRec(prev_btn, COL_BG_TOP);
        DrawRectangleLinesEx(prev_btn, 1.0f, COL_PANEL_BD);
        ui_text_centered(fonts->regular, "Awal Pemaparan Materi", prev_btn, 15.5f, COL_MUTED);
    }

    Rectangle next_btn = { bot_bar.x + bot_bar.width - 248.0f, bot_bar.y + 5.0f, 240.0f, bot_h - 10.0f };
    if (m->slide < MATERI_SLIDE_COUNT - 1) {
        if (ui_button(fonts->bold, next_btn, "Materi Berikutnya >", true, COL_GOLD)) {
            m->slide++;
        }
    } else {
        if (ui_button(fonts->bold, next_btn, "Mulai Praktik: Manual CPU ->", true, COL_EMERALD)) {
            nav = MATERI_NAV_MANUAL;
        }
    }

    char prog_txt[128];
    snprintf(prog_txt, sizeof(prog_txt),
             "Pemaparan Materi Modul Ajar A*   |   Bagian %d dari %d   (Navigasi: Panah Kiri / Kanan)",
             m->slide + 1, MATERI_SLIDE_COUNT);
    Rectangle mid_r = { prev_btn.x + prev_btn.width + 12.0f, bot_bar.y,
                        next_btn.x - (prev_btn.x + prev_btn.width) - 24.0f, bot_h };
    ui_text_centered_fit(fonts->bold, prog_txt, mid_r, 16.5f, COL_TEXT);

    return nav;
}
