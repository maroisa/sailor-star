#include "ui.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

static Font try_load_font(const char *path, int size) {
    if (FileExists(path)) {
        Font f = LoadFontEx(path, size, NULL, 0);
        if (f.texture.id > 0) {
            SetTextureFilter(f.texture, TEXTURE_FILTER_BILINEAR);
            return f;
        }
    }
    return GetFontDefault();
}

void ui_load_fonts(UIFonts *f) {
    Font def = GetFontDefault();
    // Prefer bundled local assets/fonts/ (works on both WebAssembly & Desktop), fallback to system paths
    f->regular = try_load_font("assets/fonts/NotoSans-Regular.ttf", 48);
    if (f->regular.texture.id == def.texture.id) {
        f->regular = try_load_font("/usr/share/fonts/noto/NotoSans-Regular.ttf", 48);
    }
    if (f->regular.texture.id == def.texture.id) {
        f->regular = try_load_font("/usr/share/fonts/liberation-fonts/LiberationSans-Regular.ttf", 48);
    }

    f->bold = try_load_font("assets/fonts/NotoSans-Bold.ttf", 48);
    if (f->bold.texture.id == def.texture.id) {
        f->bold = try_load_font("/usr/share/fonts/noto/NotoSans-Bold.ttf", 48);
    }
    if (f->bold.texture.id == def.texture.id) {
        f->bold = try_load_font("/usr/share/fonts/liberation-fonts/LiberationSans-Bold.ttf", 48);
    }

    f->mono = try_load_font("assets/fonts/LiberationMono-Bold.ttf", 44);
    if (f->mono.texture.id == def.texture.id) {
        f->mono = try_load_font("/usr/share/fonts/liberation-fonts/LiberationMono-Bold.ttf", 44);
    }
    f->loaded_custom = (f->regular.texture.id != def.texture.id);
}

void ui_unload_fonts(UIFonts *f) {
    Font def = GetFontDefault();
    if (f->regular.texture.id != def.texture.id) UnloadFont(f->regular);
    if (f->bold.texture.id != def.texture.id) UnloadFont(f->bold);
    if (f->mono.texture.id != def.texture.id) UnloadFont(f->mono);
}

void ui_text(Font font, const char *txt, float x, float y, float size, Color col) {
    DrawTextEx(font, txt, (Vector2){ floorf(x), floorf(y) }, size, 0.5f, col);
}

void ui_text_centered(Font font, const char *txt, Rectangle r, float size, Color col) {
    Vector2 m = MeasureTextEx(font, txt, size, 0.5f);
    float x = r.x + (r.width - m.x) * 0.5f;
    float y = r.y + (r.height - m.y) * 0.5f;
    DrawTextEx(font, txt, (Vector2){ floorf(x), floorf(y) }, size, 0.5f, col);
}

void ui_text_centered_fit(Font font, const char *txt, Rectangle r, float max_size, Color col) {
    float sz = max_size;
    Vector2 m = MeasureTextEx(font, txt, sz, 0.5f);
    float avail = r.width - 14.0f;
    if (m.x > avail && avail > 20.0f) {
        sz = sz * (avail / m.x);
        if (sz < 12.0f) sz = 12.0f;
        m = MeasureTextEx(font, txt, sz, 0.5f);
    }
    float x = r.x + (r.width - m.x) * 0.5f;
    float y = r.y + (r.height - m.y) * 0.5f;
    DrawTextEx(font, txt, (Vector2){ floorf(x), floorf(y) }, sz, 0.5f, col);
}

void ui_text_wrapped(Font font, const char *txt, Rectangle r, float size, float line_h, Color col) {
    char line[512] = "";
    char word[128] = "";
    float cy = r.y;
    const char *p = txt;

    while (*p) {
        if (*p == '\n') {
            if (line[0]) {
                ui_text(font, line, r.x, cy, size, col);
                line[0] = '\0';
            }
            cy += line_h;
            if (cy + size > r.y + r.height + 6.0f) return;
            p++;
            continue;
        }
        int wi = 0;
        while (*p && *p != ' ' && *p != '\n' && wi < 126) {
            word[wi++] = *p++;
        }
        word[wi] = '\0';
        while (*p == ' ') p++;

        char test[512];
        if (line[0]) snprintf(test, sizeof(test), "%.350s %.120s", line, word);
        else snprintf(test, sizeof(test), "%.120s", word);

        Vector2 m = MeasureTextEx(font, test, size, 0.5f);
        if (m.x > r.width && line[0]) {
            ui_text(font, line, r.x, cy, size, col);
            cy += line_h;
            if (cy + size > r.y + r.height + 6.0f) return;
            snprintf(line, sizeof(line), "%s", word);
        } else {
            memcpy(line, test, sizeof(line));
        }
    }
    if (line[0] && cy + size <= r.y + r.height + 6.0f) {
        ui_text(font, line, r.x, cy, size, col);
    }
}

void ui_draw_ocean_bg(int w, int h, float t) {
    DrawRectangleGradientV(0, 0, w, h, COL_BG_TOP, COL_BG_BOT);
    // Subtle warm golden stars in dark night sky
    for (int i = 0; i < 30; i++) {
        float sx = (float)((i * 197 + 43) % w);
        float sy = (float)((i * 89 + 17) % (h / 2));
        float a = 0.18f + 0.20f * sinf(t * 2.0f + (float)i * 1.3f);
        DrawCircleV((Vector2){sx, sy}, (i % 3 == 0) ? 2.0f : 1.2f, ColorAlpha(COL_GOLD, a));
    }
    // Very understated neutral ripples
    for (int row = 0; row < 5; row++) {
        float by = (float)(h - 240 + row * 48);
        for (int x = 0; x < w; x += 40) {
            float y1 = by + sinf((float)x * 0.02f + t * 1.1f + (float)row) * 3.5f;
            float y2 = by + sinf((float)(x + 40) * 0.02f + t * 1.1f + (float)row) * 3.5f;
            DrawLineEx((Vector2){(float)x, y1}, (Vector2){(float)(x + 40), y2},
                       1.2f, ColorAlpha(WHITE, 0.03f));
        }
    }
}

void ui_draw_card(Rectangle r, Color fill, Color border) {
    DrawRectangleRec(r, fill);
    DrawRectangleLinesEx(r, 1.5f, border);
}

bool ui_button(Font font, Rectangle r, const char *label, bool active, Color accent) {
    Vector2 mp = GetMousePosition();
    bool hov = CheckCollisionPointRec(mp, r);
    bool clicked = hov && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);

    Color bg = active ? accent : (hov ? ColorAlpha(accent, 0.24f) : COL_PANEL_DARK);
    Color bd = active ? ColorAlpha(WHITE, 0.60f) : (hov ? accent : COL_PANEL_BD);
    Color tc = active ? (Color){12, 14, 18, 255} : COL_TEXT;
    if (active && (accent.r + accent.g + accent.b < 390)) tc = WHITE;

    DrawRectangleRec(r, bg);
    DrawRectangleLinesEx(r, active ? 2.0f : 1.5f, bd);
    ui_text_centered_fit(font, label, r, 18.0f, tc);
    return clicked;
}

bool ui_slider(Font font, Rectangle r, const char *label, float *val, float min_v, float max_v, const char *fmt) {
    char buf[96];
    snprintf(buf, sizeof(buf), fmt, label, *val);
    ui_text(font, buf, r.x, r.y, 17.0f, COL_TEXT);

    Rectangle track = { r.x, r.y + 25.0f, r.width, 9.0f };
    DrawRectangleRec(track, COL_PANEL_DARK);
    DrawRectangleLinesEx(track, 1.2f, COL_PANEL_BD);

    float norm = (*val - min_v) / (max_v - min_v);
    if (norm < 0.0f) norm = 0.0f;
    if (norm > 1.0f) norm = 1.0f;

    Rectangle fill = { track.x, track.y, track.width * norm, track.height };
    DrawRectangleRec(fill, COL_GOLD);

    Vector2 knob = { track.x + track.width * norm, track.y + track.height * 0.5f };
    Rectangle hit = { track.x - 10, track.y - 12, track.width + 20, track.height + 24 };
    Vector2 mp = GetMousePosition();
    bool changed = false;
    if (CheckCollisionPointRec(mp, hit) && IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
        float nn = (mp.x - track.x) / track.width;
        if (nn < 0.0f) nn = 0.0f;
        if (nn > 1.0f) nn = 1.0f;
        *val = min_v + nn * (max_v - min_v);
        changed = true;
    }
    DrawCircleV(knob, 9.5f, COL_GOLD);
    DrawCircleLinesV(knob, 9.5f, COL_BG_TOP);
    return changed;
}

void ui_draw_star(Vector2 center, float outer_r, float inner_r, Color fill, Color outline, float rot_deg) {
    Vector2 pts[10];
    for (int i = 0; i < 10; i++) {
        float angle = (rot_deg - 90.0f + (float)i * 36.0f) * DEG2RAD;
        float rad = (i % 2 == 0) ? outer_r : inner_r;
        pts[i] = (Vector2){ center.x + cosf(angle) * rad, center.y + sinf(angle) * rad };
    }
    for (int i = 0; i < 10; i++) {
        int nxt = (i + 1) % 10;
        DrawTriangle(center, pts[nxt], pts[i], fill);
    }
    for (int i = 0; i < 10; i++) {
        int nxt = (i + 1) % 10;
        DrawLineEx(pts[i], pts[nxt], 1.8f, outline);
    }
}

void ui_draw_ship(Vector2 center, float scale, float t, bool facing_left) {
    float bob = sinf(t * 4.0f) * 2.2f * scale;
    float cx = center.x;
    float cy = center.y + bob;
    float dir = facing_left ? -1.0f : 1.0f;

    DrawEllipse((int)cx, (int)(cy + 14.0f * scale), 18.0f * scale, 4.5f * scale, ColorAlpha(WHITE, 0.16f));

    Vector2 hl = { cx - 17.0f * scale, cy + 4.0f * scale };
    Vector2 hr = { cx + 17.0f * scale, cy + 4.0f * scale };
    Vector2 bl = { cx - 11.0f * scale, cy + 13.0f * scale };
    Vector2 br = { cx + 11.0f * scale, cy + 13.0f * scale };
    Color hull_col = (Color){ 180, 83, 9, 255 };
    Color hull_hi  = (Color){ 217, 119, 6, 255 };
    DrawTriangle(hl, bl, br, hull_col);
    DrawTriangle(hl, br, hr, hull_hi);
    DrawLineEx(hl, hr, 2.0f * scale, (Color){254, 243, 199, 255});

    Vector2 mast_b = { cx, cy + 4.0f * scale };
    Vector2 mast_t = { cx, cy - 18.0f * scale };
    DrawLineEx(mast_b, mast_t, 2.5f * scale, (Color){253, 230, 138, 255});

    Vector2 s1 = { cx + 1.5f * dir * scale, cy - 16.0f * scale };
    Vector2 s2 = { cx + 1.5f * dir * scale, cy + 2.0f * scale };
    Vector2 s3 = { cx + 15.0f * dir * scale, cy + 1.0f * scale };
    if (dir > 0) DrawTriangle(s1, s2, s3, (Color){248, 250, 252, 255});
    else         DrawTriangle(s1, s3, s2, (Color){248, 250, 252, 255});

    Vector2 j1 = { cx - 1.5f * dir * scale, cy - 13.0f * scale };
    Vector2 j2 = { cx - 1.5f * dir * scale, cy + 1.5f * scale };
    Vector2 j3 = { cx - 11.0f * dir * scale, cy + 1.0f * scale };
    if (dir > 0) DrawTriangle(j1, j3, j2, (Color){203, 213, 225, 255});
    else         DrawTriangle(j1, j2, j3, (Color){203, 213, 225, 255});

    float fl = sinf(t * 8.0f) * 2.0f * scale;
    Vector2 f1 = mast_t;
    Vector2 f2 = { cx, cy - 13.5f * scale };
    Vector2 f3 = { cx - 8.5f * dir * scale, cy - 15.5f * scale + fl };
    if (dir > 0) DrawTriangle(f1, f3, f2, COL_RED);
    else         DrawTriangle(f1, f2, f3, COL_RED);
}

void ui_draw_reef_tile(Rectangle cell) {
    DrawRectangleRec(cell, COL_REEF);
    DrawRectangleLinesEx(cell, 1.5f, COL_REEF_HI);
    Vector2 c1 = { cell.x + cell.width * 0.36f, cell.y + cell.height * 0.58f };
    Vector2 c2 = { cell.x + cell.width * 0.66f, cell.y + cell.height * 0.54f };
    float r1 = cell.width * 0.22f;
    float r2 = cell.width * 0.17f;
    DrawPoly(c1, 6, r1, 18.0f, (Color){82, 86, 94, 255});
    DrawPoly(c2, 5, r2, -12.0f, (Color){106, 110, 120, 255});
    DrawPolyLinesEx(c1, 6, r1, 18.0f, 1.2f, (Color){156, 162, 174, 150});
}

void ui_draw_storm_tile(Rectangle cell, float t) {
    DrawRectangleRec(cell, COL_STORM);
    DrawRectangleLinesEx(cell, 1.5f, COL_STORM_RING);
    Vector2 ctr = { cell.x + cell.width * 0.5f, cell.y + cell.height * 0.5f };
    float r = cell.width * 0.30f;
    float ang = t * 90.0f;
    DrawCircleSectorLines(ctr, r, ang, ang + 220.0f, 12, ColorAlpha(COL_STORM_RING, 0.78f));
    DrawCircleSectorLines(ctr, r * 0.58f, -ang * 1.4f, -ang * 1.4f + 210.0f, 10, ColorAlpha(WHITE, 0.55f));
}

bool ui_draw_grid(const UIFonts *fonts, const SearchState *st, Rectangle bounds,
                  float t, const GridRenderOpts *opts, GridPos *out_hovered) {
    int rows = st->map.rows;
    int cols = st->map.cols;
    float gap = (cols >= 9) ? 4.0f : 6.0f;
    float cell_w = (bounds.width - gap * (cols - 1)) / (float)cols;
    float cell_h = (bounds.height - gap * (rows - 1)) / (float)rows;
    float cs = (cell_w < cell_h) ? cell_w : cell_h;

    float total_w = cs * cols + gap * (cols - 1);
    float total_h = cs * rows + gap * (rows - 1);
    float ox = bounds.x + (bounds.width - total_w) * 0.5f;
    float oy = bounds.y + (bounds.height - total_h) * 0.5f;

    bool on_path[MAX_ROWS][MAX_COLS] = {0};
    for (int i = 0; i < st->path_len; i++) {
        on_path[st->path[i].r][st->path[i].c] = true;
    }

    Vector2 mp = GetMousePosition();
    bool has_hover = false;

    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            Rectangle cell = { ox + c * (cs + gap), oy + r * (cs + gap), cs, cs };
            bool hov = CheckCollisionPointRec(mp, cell);
            if (hov) {
                has_hover = true;
                if (out_hovered) *out_hovered = (GridPos){ r, c };
            }

            int tile = st->map.tiles[r][c];
            bool is_start  = (r == st->map.start.r && c == st->map.start.c);
            bool is_goal   = (r == st->map.goal.r  && c == st->map.goal.c);
            bool is_open   = st->in_open[r][c] && !st->in_closed[r][c];
            bool is_closed = st->in_closed[r][c];
            bool is_path   = st->found && on_path[r][c];

            if (tile == TILE_REEF) {
                ui_draw_reef_tile(cell);
            } else if (tile == TILE_STORM && !is_path) {
                ui_draw_storm_tile(cell, t);
                if (is_open) DrawRectangleLinesEx(cell, 2.5f, COL_OPEN_BD);
                else if (is_closed) DrawRectangleLinesEx(cell, 2.0f, COL_CLOSED_BD);
            } else {
                Color bg = COL_WATER;
                Color bd = COL_WATER_LINE;
                float thick = 1.4f;
                if (is_path) {
                    bg = (tile == TILE_STORM) ? (Color){44, 58, 72, 255} : COL_PATH_BG;
                    bd = COL_PATH_BD;
                    thick = 2.6f;
                } else if (is_open) {
                    bg = COL_OPEN_BG;
                    bd = COL_OPEN_BD;
                    thick = (opts && opts->interactive_open && hov) ? 3.5f : 2.3f;
                } else if (is_closed) {
                    bg = COL_CLOSED_BG;
                    bd = COL_CLOSED_BD;
                    thick = 1.6f;
                }
                DrawRectangleRec(cell, bg);
                if (!is_open && !is_closed && !is_path && cs >= 36.0f) {
                    float wy = cell.y + cell.height * 0.62f + sinf(t * 2.0f + r + c) * 1.4f;
                    DrawLineEx((Vector2){cell.x + cs * 0.22f, wy}, (Vector2){cell.x + cs * 0.78f, wy},
                               1.2f, ColorAlpha(WHITE, 0.06f));
                }
                DrawRectangleLinesEx(cell, thick, bd);
            }

            if (opts && opts->highlight_best && r == opts->hint_cell.r && c == opts->hint_cell.c) {
                float pulse = 0.55f + 0.45f * sinf(t * 7.0f);
                DrawRectangleLinesEx(
                    (Rectangle){cell.x - 3, cell.y - 3, cell.width + 6, cell.height + 6},
                    3.8f, ColorAlpha(COL_GOLD, pulse)
                );
            }

            if (st->has_last_popped && r == st->last_popped.r && c == st->last_popped.c && !st->finished) {
                DrawRectangleLinesEx(cell, 3.0f, WHITE);
            }

            if (tile == TILE_STORM && cs >= 42.0f && !is_start && !is_goal) {
                ui_text(fonts->bold, "~3", cell.x + cell.width - 25.0f, cell.y + 3.0f, 14.5f, COL_STORM_RING);
            }

            Vector2 ctr = { cell.x + cs * 0.5f, cell.y + cs * 0.5f };
            if (is_goal) {
                float pulse = 1.0f + 0.08f * sinf(t * 4.5f);
                DrawCircleV(ctr, cs * 0.36f * pulse, ColorAlpha(COL_GOLD, 0.22f));
                ui_draw_star(ctr, cs * 0.30f * pulse, cs * 0.13f * pulse, COL_GOLD, (Color){180, 83, 9, 255}, sinf(t * 1.5f) * 8.0f);
            }
            if (is_start) {
                DrawCircleV(ctr, cs * 0.34f, ColorAlpha(COL_GOLD, 0.15f));
                if (!opts || !opts->show_ship || !st->found) {
                    ui_draw_ship(ctr, cs / 58.0f, t, false);
                } else {
                    ui_text_centered(fonts->bold, "S", cell, cs * 0.38f, COL_GOLD);
                }
            }

            // Larger, crisp g / h / f values
            if (opts && opts->show_ghf && tile != TILE_REEF && (is_open || is_closed) && cs >= 42.0f) {
                if (!is_start && !is_goal) {
                    char fbuf[24], ghbuf[32];
                    if (st->mode == ALG_DIJKSTRA) {
                        snprintf(fbuf, sizeof(fbuf), "g=%.0f", st->g_score[r][c]);
                        ui_text_centered_fit(fonts->bold, fbuf, cell, cs * 0.30f, is_path ? WHITE : COL_TEXT);
                    } else if (st->mode == ALG_GREEDY) {
                        snprintf(fbuf, sizeof(fbuf), "h=%.0f", st->h_score[r][c]);
                        ui_text_centered_fit(fonts->bold, fbuf, cell, cs * 0.30f, is_path ? WHITE : COL_GOLD);
                    } else {
                        if (st->allow_diag || fabsf(st->f_score[r][c] - roundf(st->f_score[r][c])) > 0.05f) {
                            snprintf(fbuf, sizeof(fbuf), "f=%.1f", st->f_score[r][c]);
                            snprintf(ghbuf, sizeof(ghbuf), "%.0f+%.1f", st->g_score[r][c], st->h_score[r][c]);
                        } else {
                            snprintf(fbuf, sizeof(fbuf), "f=%.0f", st->f_score[r][c]);
                            snprintf(ghbuf, sizeof(ghbuf), "g%.0f h%.0f", st->g_score[r][c], st->h_score[r][c]);
                        }
                        Rectangle top_r = { cell.x, cell.y + cs * 0.10f, cs, cs * 0.46f };
                        Rectangle bot_r = { cell.x, cell.y + cs * 0.56f, cs, cs * 0.36f };
                        ui_text_centered_fit(fonts->bold, fbuf, top_r, cs * 0.28f, is_open ? COL_GOLD : WHITE);
                        ui_text_centered_fit(fonts->regular, ghbuf, bot_r, cs * 0.21f, COL_MUTED);
                    }
                } else if (is_open && (is_start || is_goal) && cs >= 54.0f) {
                    char fbuf[20];
                    snprintf(fbuf, sizeof(fbuf), "f=%.0f", st->f_score[r][c]);
                    ui_text(fonts->bold, fbuf, cell.x + 5, cell.y + 3, 15.0f, COL_GOLD);
                }
            } else if (opts && opts->show_coords && tile == TILE_WATER && !is_start && !is_goal && cs >= 48.0f) {
                char cbuf[16];
                snprintf(cbuf, sizeof(cbuf), "%d,%d", r, c);
                ui_text_centered(fonts->regular, cbuf, cell, 15.0f, ColorAlpha(COL_MUTED, 0.50f));
            }
        }
    }

    if (st->found && st->path_len >= 2) {
        Color line_col = COL_GOLD;

        for (int i = 0; i < st->path_len - 1; i++) {
            Vector2 p1 = { ox + st->path[i].c * (cs + gap) + cs * 0.5f,
                           oy + st->path[i].r * (cs + gap) + cs * 0.5f };
            Vector2 p2 = { ox + st->path[i+1].c * (cs + gap) + cs * 0.5f,
                           oy + st->path[i+1].r * (cs + gap) + cs * 0.5f };
            DrawLineEx(p1, p2, 4.2f, ColorAlpha(line_col, 0.88f));
            DrawCircleV(p1, 4.2f, line_col);
        }

        if (opts && opts->show_ship) {
            float prog = opts->ship_progress;
            if (prog < 0.0f) prog = 0.0f;
            if (prog > 1.0f) prog = 1.0f;
            float seg_f = prog * (float)(st->path_len - 1);
            int idx = (int)seg_f;
            if (idx >= st->path_len - 1) idx = st->path_len - 2;
            float frac = seg_f - (float)idx;

            Vector2 p1 = { ox + st->path[idx].c * (cs + gap) + cs * 0.5f,
                           oy + st->path[idx].r * (cs + gap) + cs * 0.5f };
            Vector2 p2 = { ox + st->path[idx+1].c * (cs + gap) + cs * 0.5f,
                           oy + st->path[idx+1].r * (cs + gap) + cs * 0.5f };
            Vector2 cur = { p1.x + (p2.x - p1.x) * frac, p1.y + (p2.y - p1.y) * frac };
            bool face_left = (p2.x < p1.x - 1.0f);
            ui_draw_ship(cur, cs / 54.0f, t, face_left);
        }
    }

    return has_hover;
}
