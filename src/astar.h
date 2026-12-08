#ifndef SAILOR_ASTAR_H
#define SAILOR_ASTAR_H

#include <stdbool.h>

#define MAX_ROWS 12
#define MAX_COLS 14
#define MAX_CELLS (MAX_ROWS * MAX_COLS)
#define MAX_LOG   256
#define MAX_HEAP  4096

// Terrain tile types
typedef enum {
    TILE_WATER = 0,   // Laut tenang (cost = 1)
    TILE_REEF  = 1,   // Pulau karang / tembok (impassable)
    TILE_STORM = 2    // Arus badai / lumpur (cost = 3)
} TileType;

// Algorithm modes
typedef enum {
    ALG_ASTAR = 0,    // f = g + w * h
    ALG_DIJKSTRA = 1, // f = g
    ALG_GREEDY = 2    // f = h
} AlgMode;

// Bug Clinic simulation flags
typedef enum {
    BUG_NONE = 0,
    BUG_NEG_WRAP = 1,   // Lupa 0 <= nr/nc -> wrap-around indeks -1
    BUG_NO_CLOSED = 2,  // Lupa closed_set -> infinite loop di peta buntu
    BUG_NO_REVERSE = 3, // Lupa path.reverse() -> kapal jalan mundur G -> S
    BUG_GREEDY_F = 4    // Lupa + g (f = h) -> jalur suboptimal 14 vs 10
} BugType;

typedef struct {
    int r;
    int c;
} GridPos;

typedef struct {
    float f;
    float h;
    int r;
    int c;
} HeapNode;

typedef struct {
    int step_no;
    GridPos popped;
    float g;
    float h;
    float f;
    bool reached_goal;
    int new_neighbors;
} TraceEntry;

typedef struct {
    int rows;
    int cols;
    int tiles[MAX_ROWS][MAX_COLS];
    GridPos start;
    GridPos goal;
} GridMap;

typedef struct {
    GridMap map;
    AlgMode mode;
    bool allow_diag;
    float h_weight;      // default 1.0f (admissible)
    BugType bug_type;

    // Heap (Open Set)
    HeapNode heap[MAX_HEAP];
    int heap_size;

    // Per-cell state
    float g_score[MAX_ROWS][MAX_COLS];
    float h_score[MAX_ROWS][MAX_COLS];
    float f_score[MAX_ROWS][MAX_COLS];
    bool in_open[MAX_ROWS][MAX_COLS];
    bool in_closed[MAX_ROWS][MAX_COLS];
    GridPos came_from[MAX_ROWS][MAX_COLS];
    bool has_parent[MAX_ROWS][MAX_COLS];

    // Execution status & telemetry
    bool finished;
    bool found;
    bool infinite_loop_hit;
    int expanded_count;
    float final_cost;
    GridPos last_popped;
    bool has_last_popped;

    // Reconstructed path
    GridPos path[MAX_CELLS];
    int path_len;

    // Trace table log
    TraceEntry log[MAX_LOG];
    int log_count;
} SearchState;

// Heuristic helpers
float astar_heuristic(GridPos a, GridPos b, bool allow_diag);
float astar_tile_cost(int tile, bool is_diag);

// Lifecycle
void search_init(SearchState *st, const GridMap *map, AlgMode mode,
                 bool allow_diag, float h_weight, BugType bug_type);

// Execute exactly ONE node expansion step. Returns true if still running.
bool search_step(SearchState *st);

// Execute until finished (with safety cap for BUG_NO_CLOSED).
void search_run_all(SearchState *st);

// Manual Mode ("Be The A* CPU") helpers:
// Returns the best candidate currently in Open Set (lowest f, then h, then r, then c).
bool search_get_best_open(const SearchState *st, GridPos *out_pos);

// Expand a specific cell chosen by the student (must be in Open Set).
// Returns true if it matches optimal f (and h tie-break if strict), or expands it if valid.
bool search_is_optimal_open_choice(const SearchState *st, GridPos chosen);
bool search_expand_cell(SearchState *st, GridPos chosen);

// Built-in verified curriculum maps (directly matching Modul Ajar A*)
GridMap map_lkpd_4x4(void);
GridMap map_bahan_5x6(void);
GridMap map_scenario_6x6(int index); // 0..4
const char *map_scenario_name(int index);
GridMap map_terrain_8x10(void);
GridMap map_bug_case(int case_idx);  // 0..3

#endif // SAILOR_ASTAR_H
