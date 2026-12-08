#include "mode_bugs.h"
#include <stdio.h>
#include <string.h>

typedef struct {
    const char *tab_label;
    const char *title;
    BugType bug_type;
    const char *symptom_buggy;
    const char *symptom_fixed;
    const char *code_lines[9];
    int buggy_line_idx;
    const char *fixed_line_text;
    const char *choices[3];
    int correct_choice;
    const char *wrong_hint[3];
} BugCaseDef;

static const BugCaseDef BUG_CASES[4] = {
    {
        "1. Teleport (-1)",
        "Kasus 1: Kapal Teleport Tembus Tepi (Negative-Index Wrap)",
        BUG_NEG_WRAP,
        "BUG AKTIF: Kapal di baris r=0 mengecek arah atas (nr=-1). Di Python grid[-1][c] sah menunjuk baris terbawah (r=5), sehingga kapal teleport menembus karang!",
        "DIPERBAIKI: Batas 0 <= nr < rows dan 0 <= nc < cols aktif! Kapal tidak lagi teleport dan mengenali karang penghalang dengan benar.",
        {
            "1 | for dr, dc in [(-1,0), (1,0), (0,-1), (0,1)]:",
            "2 |     nr, nc = curr[0] + dr, curr[1] + dc",
            "3 |     if nr < rows and nc < cols and grid[nr][nc] == 0:",
            "4 |         tg = g_score[curr] + 1",
            "5 |         if tg < g_score.get((nr, nc), 10**9):",
            "6 |             came_from[(nr, nc)] = curr",
            "7 |             g_score[(nr, nc)] = tg",
            "8 |             nf = tg + manhattan((nr, nc), goal)",
            "9 |             heapq.heappush(open_heap, (nf, (nr, nc)))"
        },
        2,
        "3 |     if 0 <= nr < rows and 0 <= nc < cols and grid[nr][nc] == 0:",
        {
            "A. Ubah baris 3: if 0 <= nr < rows and 0 <= nc < cols and grid[nr][nc] == 0:",
            "B. Ubah baris 4: tg = g_score[curr] + 2",
            "C. Hapus arah (-1, 0) agar kapal tidak pernah bergerak ke atas"
        },
        0,
        {
            "",
            "Mengubah biaya langkah (+2) tidak mencegah indeks negatif nr = -1 mengakses grid[-1][nc].",
            "Menghapus arah atas membuat kapal cacat di peta normal; cukup cek batas >= 0."
        }
    },
    {
        "2. Infinite Loop",
        "Kasus 2: Pusaran Abadi pada Teluk Buntu (Lupa Closed Set)",
        BUG_NO_CLOSED,
        "BUG AKTIF: Pada teluk buntu total, node terus diekspansi bolak-balik tanpa henti hingga menyentuh batas pengaman 120 iterasi (INFINITE LOOP)!",
        "DIPERBAIKI: closed_set.add(curr) aktif! Setelah mengevaluasi 15 petak terjangkau, pencarian berhenti aman dan mengembalikan None.",
        {
            "1 | while open_heap:",
            "2 |     f, curr = heapq.heappop(open_heap)",
            "3 |     if curr in closed_set:",
            "4 |         continue",
            "5 |     # <-- Hilang: curr tidak pernah ditandai selesai!",
            "6 |     if curr == goal:",
            "7 |         return reconstruct_path(came_from, start, goal)",
            "8 |     for nxt in get_neighbors(grid, curr):",
            "9 |         update_and_push(open_heap, nxt)"
        },
        4,
        "5 |     closed_set.add(curr)   # Tandai node sudah diekspansi!",
        {
            "A. Ganti while open_heap: menjadi for i in range(5):",
            "B. Tambahkan baris 5: closed_set.add(curr)",
            "C. Hapus pengecekan if curr == goal:"
        },
        1,
        {
            "Membatasi loop ke 5 iterasi membuat peta besar tidak akan pernah selesai sampai Goal.",
            "",
            "Menghapus cek Goal justru membuat algoritma tidak berhenti meski sudah tiba di Bintang!"
        }
    },
    {
        "3. Jalan Mundur",
        "Kasus 3: Kapal Berlayar Mundur Goal -> Start (Lupa Reverse)",
        BUG_NO_REVERSE,
        "BUG AKTIF: Rute direkonstruksi mundur lewat came_from dari Goal (2,5) ke Start (2,0), tetapi lupa dibalik sehingga kapal berlayar terbalik!",
        "DIPERBAIKI: path.reverse() membalik urutan koordinat sehingga kapal berlayar mulus dari Start (2,0) menuju Bintang Mercusuar (2,5)!",
        {
            "1 | if curr == goal:",
            "2 |     path = []",
            "3 |     node = goal",
            "4 |     while node in came_from:",
            "5 |         path.append(node)",
            "6 |         node = came_from[node]",
            "7 |     path.append(start)",
            "8 |     return path   # <-- Urutan masih Goal -> Start!",
            "9 | "
        },
        7,
        "8 |     path.reverse(); return path   # Urut Start -> Goal!",
        {
            "A. Ganti path.append(start) menjadi path.append(goal)",
            "B. Hapus kamus came_from agar tidak menelusuri mundur",
            "C. Panggil path.reverse() sebelum return path pada baris 8"
        },
        2,
        {
            "Menambah goal dua kali tidak membalik urutan jalur dan menghilangkan titik Start.",
            "Kamus came_from wajib ada untuk mengetahui induk setiap langkah rute terpendek.",
            ""
        }
    },
    {
        "4. Jebakan f=h",
        "Kasus 4: Rute Memutar 14 Langkah (Bug Greedy f = h)",
        BUG_GREEDY_F,
        "BUG AKTIF: Nilai prioritas hanya memakai heuristik nh (lupa menambah biaya nyata tg). Kapal terpancing masuk lorong memutar 14 langkah (seharusnya 10)!",
        "DIPERBAIKI: Prioritas memakai nf = tg + nh (f = g + h)! Kapal A* kembali optimal menempuh tepat 10 langkah melewati jalur selatan.",
        {
            "1 | tg = g_score[curr] + 1",
            "2 | if tg < g_score.get(nxt, float('inf')):",
            "3 |     came_from[nxt] = curr",
            "4 |     g_score[nxt] = tg",
            "5 |     nh = manhattan(nxt, goal)",
            "6 |     nf = nh   # <-- Lupa menambahkan biaya nyata tg!",
            "7 |     heapq.heappush(open_heap, (nf, nh, nxt))",
            "8 | ",
            "9 | "
        },
        5,
        "6 |     nf = tg + nh   # Formula sejati A*: f(n) = g(n) + h(n)!",
        {
            "A. Ubah baris 6: nf = tg + nh",
            "B. Ubah baris 6: nf = nh * 3",
            "C. Ubah baris 5: nh = 0 (jadikan semua heuristik nol)"
        },
        0,
        {
            "",
            "Mengalikan nh * 3 tetap mengabaikan tg dan melanggar syarat admissible (overestimate).",
            "Mengubah nh = 0 menjadikannya Dijkstra (boros ekspansi), bukan A*!"
        }
    }
};

void mode_bugs_reload(BugModeState *m) {
    GridMap gm = map_bug_case(m->active_case);
    BugType bt = m->fixed[m->active_case] ? BUG_NONE : BUG_CASES[m->active_case].bug_type;
    search_init(&m->st, &gm, ALG_ASTAR, false, 1.0f, bt);
    m->accum = 0.0f;
    m->ship_prog = 0.0f;
    if (m->fixed[m->active_case]) {
        snprintf(m->feedback, sizeof(m->feedback), "%s", BUG_CASES[m->active_case].symptom_fixed);
        m->fb_color = COL_EMERALD;
    } else {
        snprintf(m->feedback, sizeof(m->feedback), "%s", BUG_CASES[m->active_case].symptom_buggy);
        m->fb_color = COL_RED;
    }
}

void mode_bugs_init(BugModeState *m) {
    memset(m, 0, sizeof(*m));
    m->active_case = 0;
    mode_bugs_reload(m);
}

void mode_bugs_update_draw(BugModeState *m, const UIFonts *fonts,
                           int w, int h, float t, float dt) {
    float pad = 20.0f;
    float top = 84.0f;

    int fixed_total = 0;
    for (int i = 0; i < 4; i++) if (m->fixed[i]) fixed_total++;

    float pill_w = 230.0f;
    float tw = ((float)w - 2.0f * pad - pill_w - 4.0f * 10.0f) / 4.0f;
    for (int i = 0; i < 4; i++) {
        char lbl[48];
        snprintf(lbl, sizeof(lbl), "%s%s", BUG_CASES[i].tab_label, m->fixed[i] ? " [OK]" : " [!]");
        Color acc = m->fixed[i] ? COL_EMERALD : COL_RED;
        if (ui_button(fonts->bold, (Rectangle){pad + i * (tw + 10), top, tw, 40}, lbl, m->active_case == i, acc)) {
            m->active_case = i;
            mode_bugs_reload(m);
        }
    }

    char prog_buf[48];
    snprintf(prog_buf, sizeof(prog_buf), "Diperbaiki: %d / 4", fixed_total);
    Rectangle pill = { (float)w - pad - pill_w, top, pill_w, 40 };
    ui_draw_card(pill, ColorAlpha(fixed_total == 4 ? COL_EMERALD : COL_GOLD, 0.16f),
                 fixed_total == 4 ? COL_EMERALD : COL_GOLD);
    ui_text_centered(fonts->bold, prog_buf, pill, 18.0f, fixed_total == 4 ? COL_EMERALD : COL_GOLD);

    if (!m->st.finished) {
        float spd = (m->active_case == 1 && !m->fixed[1]) ? 32.0f : 7.0f;
        m->accum += dt * spd;
        while (m->accum >= 1.0f && !m->st.finished) {
            m->accum -= 1.0f;
            search_step(&m->st);
        }
    } else if (m->st.found) {
        m->ship_prog += dt * 0.45f;
        if (m->ship_prog > 1.0f) m->ship_prog = 0.0f;
    }

    const BugCaseDef *bc = &BUG_CASES[m->active_case];
    bool is_fixed = m->fixed[m->active_case];

    // Left Simulation Board
    float left_w = ((float)w - 3.0f * pad) * 0.46f;
    Rectangle sim_card = { pad, top + 52, left_w, (float)h - top - 72 };
    ui_draw_card(sim_card, COL_PANEL, is_fixed ? COL_EMERALD : COL_RED);

    ui_text(fonts->bold, is_fixed ? "SIMULASI NORMAL (FIXED)" : "SIMULASI BUG AKTIF!",
            sim_card.x + 16, sim_card.y + 12, 18.5f, is_fixed ? COL_EMERALD : COL_RED);

    if (ui_button(fonts->bold, (Rectangle){sim_card.x + sim_card.width - 148, sim_card.y + 8, 134, 32}, "Putar Ulang", false, COL_GOLD)) {
        mode_bugs_reload(m);
    }

    GridRenderOpts ro = {
        .show_ghf = true, .show_coords = true, .highlight_best = false,
        .interactive_open = false, .ship_progress = m->ship_prog, .show_ship = true,
        .show_teleport_arc = (!is_fixed && m->active_case == 0)
    };
    Rectangle gbounds = { sim_card.x + 18, sim_card.y + 50, sim_card.width - 36, sim_card.height - 208 };
    ui_draw_grid(fonts, &m->st, gbounds, t, &ro, NULL);

    char mbuf[128];
    if (m->st.infinite_loop_hit) {
        snprintf(mbuf, sizeof(mbuf), "INFINITE LOOP! Ekspansi menyentuh batas %d node!", m->st.expanded_count);
    } else if (m->st.finished && !m->st.found) {
        snprintf(mbuf, sizeof(mbuf), "Status: Buntu (None)  |  Node Diekspansi: %d", m->st.expanded_count);
    } else if (m->st.found) {
        snprintf(mbuf, sizeof(mbuf), "Cost = %.0f  |  Node = %d  |  Awal Path: (%d,%d)",
                 m->st.final_cost, m->st.expanded_count, m->st.path[0].r, m->st.path[0].c);
    } else {
        snprintf(mbuf, sizeof(mbuf), "Menjalankan simulasi... Node: %d", m->st.expanded_count);
    }
    ui_text(fonts->bold, mbuf, sim_card.x + 16, sim_card.y + sim_card.height - 146, 16.5f,
            m->st.infinite_loop_hit ? COL_RED : COL_GOLD);

    Rectangle dbox = { sim_card.x + 14, sim_card.y + sim_card.height - 116, sim_card.width - 28, 102 };
    ui_draw_card(dbox, ColorAlpha(m->fb_color, 0.14f), m->fb_color);
    ui_text_wrapped(fonts->bold, m->feedback,
                    (Rectangle){dbox.x + 12, dbox.y + 10, dbox.width - 24, dbox.height - 14},
                    16.0f, 21.0f, COL_TEXT);

    // Right Code Inspector & Fix Choices
    float rx = pad + left_w + pad;
    float rw = (float)w - rx - pad;
    Rectangle rcard = { rx, top + 52, rw, (float)h - top - 72 };
    ui_draw_card(rcard, COL_PANEL, COL_PANEL_BD);

    ui_text_wrapped(fonts->bold, bc->title, (Rectangle){rcard.x + 16, rcard.y + 12, rcard.width - 32, 44},
                    19.0f, 23.0f, COL_GOLD);

    Rectangle code_box = { rcard.x + 14, rcard.y + 58, rcard.width - 28, 282 };
    ui_draw_card(code_box, COL_PANEL_DARK, is_fixed ? COL_EMERALD : COL_PANEL_BD);
    ui_text(fonts->bold, "KODE PYTHON PATHQUEST:", code_box.x + 12, code_box.y + 8, 15.0f, COL_GOLD);

    for (int ln = 0; ln < 9; ln++) {
        float ly = code_box.y + 34.0f + (float)ln * 26.5f;
        bool is_target = (ln == bc->buggy_line_idx);
        const char *line_txt = (is_target && is_fixed) ? bc->fixed_line_text : bc->code_lines[ln];
        if (is_target) {
            Color hl = is_fixed ? ColorAlpha(COL_EMERALD, 0.24f) : ColorAlpha(COL_RED, 0.26f);
            DrawRectangle((int)code_box.x + 6, (int)ly - 2, (int)code_box.width - 12, 24, hl);
        }
        Color tc = is_target ? (is_fixed ? COL_EMERALD : (Color){254, 202, 202, 255}) : COL_TEXT;
        float csz = 15.5f;
        Vector2 cm = MeasureTextEx(fonts->mono, line_txt, csz, 0.5f);
        if (cm.x > code_box.width - 24.0f) csz = csz * ((code_box.width - 24.0f) / cm.x);
        ui_text(fonts->mono, line_txt, code_box.x + 12, ly, csz, tc);
    }

    float fy = code_box.y + code_box.height + 14.0f;
    ui_text(fonts->bold, "PILIH PERBAIKAN KODE YANG TEPAT:", rcard.x + 16, fy, 17.5f, COL_GOLD);
    fy += 30.0f;

    for (int c = 0; c < 3; c++) {
        Rectangle cr = { rcard.x + 14, fy + c * 72.0f, rcard.width - 28, 64.0f };
        Vector2 mp = GetMousePosition();
        bool hov = CheckCollisionPointRec(mp, cr);
        bool is_right = (c == bc->correct_choice);
        Color bg = (is_fixed && is_right) ? ColorAlpha(COL_EMERALD, 0.22f)
                 : (hov ? ColorAlpha(COL_GOLD, 0.16f) : COL_PANEL_DARK);
        Color bd = (is_fixed && is_right) ? COL_EMERALD : (hov ? COL_GOLD : COL_PANEL_BD);
        ui_draw_card(cr, bg, bd);
        ui_text_wrapped(fonts->bold, bc->choices[c],
                        (Rectangle){cr.x + 14, cr.y + 10, cr.width - 28, cr.height - 14},
                        16.0f, 21.0f, (is_fixed && is_right) ? COL_EMERALD : COL_TEXT);

        if (hov && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !is_fixed) {
            if (is_right) {
                m->fixed[m->active_case] = true;
                mode_bugs_reload(m);
            } else {
                snprintf(m->feedback, sizeof(m->feedback), "Coba lagi! %s", bc->wrong_hint[c]);
                m->fb_color = COL_AMBER;
            }
        }
    }

    if (is_fixed) {
        if (ui_button(fonts->bold, (Rectangle){rcard.x + 14, rcard.y + rcard.height - 48, 220, 38},
                      "Tampilkan Bug Lagi", false, COL_AMBER)) {
            m->fixed[m->active_case] = false;
            mode_bugs_reload(m);
        }
        if (m->active_case < 3) {
            if (ui_button(fonts->bold, (Rectangle){rcard.x + rcard.width - 234, rcard.y + rcard.height - 48, 220, 38},
                          "Kasus Berikutnya ->", true, COL_EMERALD)) {
                m->active_case++;
                mode_bugs_reload(m);
            }
        }
    }
}
