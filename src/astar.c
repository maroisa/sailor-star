#include "astar.h"
#include <math.h>
#include <string.h>

#define INF_COST 1e9f
#define BUG_LOOP_CAP 120

static inline bool pos_eq(GridPos a, GridPos b) {
    return a.r == b.r && a.c == b.c;
}

float astar_heuristic(GridPos a, GridPos b, bool allow_diag) {
    float dr = fabsf((float)(a.r - b.r));
    float dc = fabsf((float)(a.c - b.c));
    if (!allow_diag) {
        return dr + dc; // Manhattan (admissible for 4-dir)
    }
    return sqrtf(dr * dr + dc * dc); // Euclidean (admissible for 8-dir)
}

float astar_tile_cost(int tile, bool is_diag) {
    float base = (tile == TILE_STORM) ? 3.0f : 1.0f;
    return is_diag ? base * 1.41421356f : base;
}

static bool heap_less(HeapNode a, HeapNode b) {
    const float eps = 1e-4f;
    if (fabsf(a.f - b.f) > eps) return a.f < b.f;
    if (fabsf(a.h - b.h) > eps) return a.h < b.h;
    if (a.r != b.r) return a.r < b.r;
    return a.c < b.c;
}

static void heap_push(SearchState *st, HeapNode n) {
    if (st->heap_size >= MAX_HEAP) return;
    int idx = st->heap_size++;
    st->heap[idx] = n;
    while (idx > 0) {
        int parent = (idx - 1) / 2;
        if (heap_less(st->heap[idx], st->heap[parent])) {
            HeapNode tmp = st->heap[idx];
            st->heap[idx] = st->heap[parent];
            st->heap[parent] = tmp;
            idx = parent;
        } else {
            break;
        }
    }
}

static HeapNode heap_pop(SearchState *st) {
    HeapNode top = st->heap[0];
    st->heap[0] = st->heap[--st->heap_size];
    int idx = 0;
    while (1) {
        int left = 2 * idx + 1;
        int right = 2 * idx + 2;
        int smallest = idx;
        if (left < st->heap_size && heap_less(st->heap[left], st->heap[smallest])) smallest = left;
        if (right < st->heap_size && heap_less(st->heap[right], st->heap[smallest])) smallest = right;
        if (smallest != idx) {
            HeapNode tmp = st->heap[idx];
            st->heap[idx] = st->heap[smallest];
            st->heap[smallest] = tmp;
            idx = smallest;
        } else {
            break;
        }
    }
    return top;
}

static float calc_f_value(const SearchState *st, float g, float h) {
    if (st->bug_type == BUG_GREEDY_F) return h;
    if (st->mode == ALG_DIJKSTRA) return g;
    if (st->mode == ALG_GREEDY) return h;
    return g + st->h_weight * h;
}

void search_init(SearchState *st, const GridMap *map, AlgMode mode,
                 bool allow_diag, float h_weight, BugType bug_type) {
    memset(st, 0, sizeof(*st));
    st->map = *map;
    st->mode = mode;
    st->allow_diag = allow_diag;
    st->h_weight = (h_weight < 0.0f) ? 0.0f : h_weight;
    st->bug_type = bug_type;

    for (int r = 0; r < MAX_ROWS; r++) {
        for (int c = 0; c < MAX_COLS; c++) {
            st->g_score[r][c] = INF_COST;
            st->h_score[r][c] = 0.0f;
            st->f_score[r][c] = INF_COST;
        }
    }

    GridPos s = map->start;
    float h0 = astar_heuristic(s, map->goal, allow_diag);
    float f0 = calc_f_value(st, 0.0f, h0);
    st->g_score[s.r][s.c] = 0.0f;
    st->h_score[s.r][s.c] = h0;
    st->f_score[s.r][s.c] = f0;
    st->in_open[s.r][s.c] = true;

    HeapNode hn = { f0, h0, s.r, s.c };
    heap_push(st, hn);
}

static void reconstruct_path(SearchState *st) {
    GridPos cur = st->map.goal;
    int len = 0;
    bool visited[MAX_ROWS][MAX_COLS] = {0};
    while (len < MAX_CELLS) {
        st->path[len++] = cur;
        if (pos_eq(cur, st->map.start)) break;
        if (visited[cur.r][cur.c]) break;
        visited[cur.r][cur.c] = true;
        if (!st->has_parent[cur.r][cur.c]) break;
        cur = st->came_from[cur.r][cur.c];
    }
    st->path_len = len;
    // Reverse unless simulating BUG_NO_REVERSE!
    if (st->bug_type != BUG_NO_REVERSE) {
        for (int i = 0; i < len / 2; i++) {
            GridPos tmp = st->path[i];
            st->path[i] = st->path[len - 1 - i];
            st->path[len - 1 - i] = tmp;
        }
    }
}

static void expand_specific(SearchState *st, GridPos curr) {
    if (st->bug_type != BUG_NO_CLOSED) {
        st->in_closed[curr.r][curr.c] = true;
    }
    st->in_open[curr.r][curr.c] = false;
    st->expanded_count++;
    st->last_popped = curr;
    st->has_last_popped = true;

    float g = st->g_score[curr.r][curr.c];
    float h = st->h_score[curr.r][curr.c];
    float f = st->f_score[curr.r][curr.c];

    if (pos_eq(curr, st->map.goal)) {
        st->finished = true;
        st->found = true;
        st->final_cost = g;
        reconstruct_path(st);
        if (st->log_count < MAX_LOG) {
            st->log[st->log_count++] = (TraceEntry){
                st->expanded_count, curr, g, h, f, true, 0
            };
        }
        return;
    }

    // Safety cap for BUG_NO_CLOSED infinite loop demo
    if (st->bug_type == BUG_NO_CLOSED && st->expanded_count >= BUG_LOOP_CAP) {
        st->finished = true;
        st->found = false;
        st->infinite_loop_hit = true;
        return;
    }

    // 4-dir or 8-dir offsets (Up, Down, Left, Right, then diagonals)
    static const int dr[8] = { -1, 1,  0, 0, -1, -1,  1, 1 };
    static const int dc[8] = {  0, 0, -1, 1, -1,  1, -1, 1 };
    int ndirs = st->allow_diag ? 8 : 4;
    int added = 0;

    for (int d = 0; d < ndirs; d++) {
        int nr = curr.r + dr[d];
        int nc = curr.c + dc[d];
        bool is_diag = (d >= 4);

        if (st->bug_type == BUG_NEG_WRAP) {
            // Simulate Python missing 0 <= nr / 0 <= nc check: -1 wraps to rows-1 / cols-1!
            if (nr >= st->map.rows || nc >= st->map.cols) continue;
            if (nr < 0) nr = st->map.rows + nr;
            if (nc < 0) nc = st->map.cols + nc;
        } else {
            if (nr < 0 || nr >= st->map.rows || nc < 0 || nc >= st->map.cols) continue;
        }

        if (st->map.tiles[nr][nc] == TILE_REEF) continue;
        // Prevent corner cutting on diagonals
        if (is_diag) {
            if (st->map.tiles[curr.r + dr[d]][curr.c] == TILE_REEF &&
                st->map.tiles[curr.r][curr.c + dc[d]] == TILE_REEF) {
                continue;
            }
        }
        if (st->bug_type != BUG_NO_CLOSED && st->in_closed[nr][nc]) continue;

        float step_c = astar_tile_cost(st->map.tiles[nr][nc], is_diag);
        float tg = g + step_c;
        bool improve = (st->bug_type == BUG_NO_CLOSED)
                       ? (tg <= st->g_score[nr][nc] + 2.0f)
                       : (tg + 1e-5f < st->g_score[nr][nc]);

        if (improve) {
            st->came_from[nr][nc] = curr;
            st->has_parent[nr][nc] = true;
            st->g_score[nr][nc] = tg;
            float nh = astar_heuristic((GridPos){nr, nc}, st->map.goal, st->allow_diag);
            float nf = calc_f_value(st, tg, nh);
            st->h_score[nr][nc] = nh;
            st->f_score[nr][nc] = nf;
            st->in_open[nr][nc] = true;
            heap_push(st, (HeapNode){ nf, nh, nr, nc });
            added++;
        }
    }

    if (st->log_count < MAX_LOG) {
        st->log[st->log_count++] = (TraceEntry){
            st->expanded_count, curr, g, h, f, false, added
        };
    }
}

bool search_step(SearchState *st) {
    if (st->finished) return false;

    while (st->heap_size > 0) {
        HeapNode top = heap_pop(st);
        if (st->bug_type != BUG_NO_CLOSED && st->in_closed[top.r][top.c]) {
            continue;
        }
        expand_specific(st, (GridPos){ top.r, top.c });
        return !st->finished;
    }

    st->finished = true;
    st->found = false;
    return false;
}

void search_run_all(SearchState *st) {
    while (!st->finished) {
        search_step(st);
    }
}

bool search_get_best_open(const SearchState *st, GridPos *out_pos) {
    bool any = false;
    HeapNode best = { INF_COST, INF_COST, 999, 999 };
    for (int r = 0; r < st->map.rows; r++) {
        for (int c = 0; c < st->map.cols; c++) {
            if (st->in_open[r][c] && !st->in_closed[r][c]) {
                HeapNode cand = { st->f_score[r][c], st->h_score[r][c], r, c };
                if (!any || heap_less(cand, best)) {
                    best = cand;
                    any = true;
                }
            }
        }
    }
    if (any && out_pos) {
        out_pos->r = best.r;
        out_pos->c = best.c;
    }
    return any;
}

bool search_is_optimal_open_choice(const SearchState *st, GridPos chosen) {
    if (chosen.r < 0 || chosen.r >= st->map.rows || chosen.c < 0 || chosen.c >= st->map.cols) return false;
    if (!st->in_open[chosen.r][chosen.c] || st->in_closed[chosen.r][chosen.c]) return false;
    GridPos best;
    if (!search_get_best_open(st, &best)) return false;
    // Any cell tied for minimum f(n) is pedagogically valid in A*!
    return fabsf(st->f_score[chosen.r][chosen.c] - st->f_score[best.r][best.c]) < 1e-4f;
}

bool search_expand_cell(SearchState *st, GridPos chosen) {
    if (st->finished) return false;
    if (!st->in_open[chosen.r][chosen.c] || st->in_closed[chosen.r][chosen.c]) return false;
    expand_specific(st, chosen);
    // Check if open set is now completely empty
    GridPos dummy;
    if (!st->finished && !search_get_best_open(st, &dummy)) {
        st->finished = true;
        st->found = false;
    }
    return true;
}

// ============================================================================
// BUILT-IN CURRICULUM MAPS (100% matching Modul Ajar A*)
// ============================================================================
static GridMap make_map_from_rows(int rows, int cols, const char **ascii, GridPos s, GridPos g) {
    GridMap m;
    memset(&m, 0, sizeof(m));
    m.rows = rows;
    m.cols = cols;
    m.start = s;
    m.goal = g;
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            char ch = ascii[r][c];
            if (ch == '#') m.tiles[r][c] = TILE_REEF;
            else if (ch == '~') m.tiles[r][c] = TILE_STORM;
            else m.tiles[r][c] = TILE_WATER;
        }
    }
    return m;
}

GridMap map_lkpd_4x4(void) {
    static const char *rows[4] = {
        "..#.",
        "..#.",
        ".#..",
        "...."
    };
    return make_map_from_rows(4, 4, rows, (GridPos){0, 0}, (GridPos){3, 3});
}

GridMap map_bahan_5x6(void) {
    static const char *rows[5] = {
        "......",
        "..##..",
        "...#..",
        "..##..",
        "......"
    };
    return make_map_from_rows(5, 6, rows, (GridPos){2, 0}, (GridPos){2, 5});
}

const char *map_scenario_name(int index) {
    static const char *names[5] = {
        "1. Laut Terbuka (Open Sea)",
        "2. Karang Tengah (Detour)",
        "3. Jebakan Greedy (Suboptimal Trap)",
        "4. Labirin Karang (Multi-Corridor)",
        "5. Teluk Buntu Total (Unreachable)"
    };
    if (index < 0 || index > 4) return names[0];
    return names[index];
}

GridMap map_scenario_6x6(int index) {
    static const char *s0[6] = {
        "......", "......", "......", "......", "......", "......"
    };
    static const char *s1[6] = {
        "......", ".####.", "....#.", ".##.#.", "......", "..##.."
    };
    static const char *s2[6] = {
        "......", ".###.#", ".#...#", ".#.###", ".#....", "......"
    };
    static const char *s3[6] = {
        "..#...", "#.#.#.", "....#.", ".####.", "......", "##.##."
    };
    static const char *s4[6] = {
        "...#..", ".#.#..", ".#.#..", "...###", ".#.#..", "...#.."
    };
    const char **sel = s0;
    if (index == 1) sel = s1;
    else if (index == 2) sel = s2;
    else if (index == 3) sel = s3;
    else if (index == 4) sel = s4;
    return make_map_from_rows(6, 6, sel, (GridPos){0, 0}, (GridPos){5, 5});
}

GridMap map_terrain_8x10(void) {
    static const char *rows[8] = {
        "..........",
        "..###~~~..",
        "..#..~~~..",
        "..#..###..",
        "....~~~~..",
        ".###~~~~..",
        ".....#....",
        ".........."
    };
    return make_map_from_rows(8, 10, rows, (GridPos){3, 0}, (GridPos){3, 9});
}

GridMap map_bug_case(int case_idx) {
    if (case_idx == 0) {
        // BUG_NEG_WRAP: Start at top row (0, 2), Goal at bottom row (5, 2) separated by a solid reef wall!
        // With bug -1 wrap-around, ship teleports straight from (0,2) -> (5,2) in 1 step!
        static const char *rows[6] = {
            "......",
            "......",
            "######",
            "......",
            "......",
            "......"
        };
        return make_map_from_rows(6, 6, rows, (GridPos){0, 2}, (GridPos){5, 2});
    }
    if (case_idx == 1) {
        // BUG_NO_CLOSED: Blocked bay -> infinite loop without closed_set!
        return map_scenario_6x6(4);
    }
    if (case_idx == 2) {
        // BUG_NO_REVERSE: Clean C-Wall map -> ship sails backwards from Goal to Start!
        return map_bahan_5x6();
    }
    // BUG_GREEDY_F: Jebakan Greedy -> takes 14 steps instead of 10!
    return map_scenario_6x6(2);
}
