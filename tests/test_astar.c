#include "../src/astar.h"
#include <assert.h>
#include <stdio.h>
#include <math.h>

int main(void) {
    SearchState st;

    // 1. LKPD 4x4 Manual Map: cost=6, expanded=9
    GridMap m4 = map_lkpd_4x4();
    search_init(&st, &m4, ALG_ASTAR, false, 1.0f, BUG_NONE);
    search_run_all(&st);
    assert(st.found && (int)roundf(st.final_cost) == 6 && st.expanded_count == 9);
    printf("[PASS] LKPD 4x4: cost=%.0f, expanded=%d\n", st.final_cost, st.expanded_count);

    // 2. Bahan Bacaan 5x6 C-Wall: A* cost=9 exp=14 vs Dijkstra cost=9 exp=25
    GridMap m5 = map_bahan_5x6();
    search_init(&st, &m5, ALG_ASTAR, false, 1.0f, BUG_NONE);
    search_run_all(&st);
    assert(st.found && (int)roundf(st.final_cost) == 9 && st.expanded_count == 14);
    SearchState sd;
    search_init(&sd, &m5, ALG_DIJKSTRA, false, 1.0f, BUG_NONE);
    search_run_all(&sd);
    assert(sd.found && (int)roundf(sd.final_cost) == 9 && sd.expanded_count == 25);
    printf("[PASS] Bahan 5x6: A*(cost=9, exp=14) vs Dijkstra(cost=9, exp=25)\n");

    // 3. All 5 LKPD 6x6 scenarios
    int exp_astar[5]   = {11, 11, 18, 16, 15};
    int exp_dijk[5]    = {36, 26, 23, 22, 15};
    int cost_astar[5]  = {10, 10, 10, 12, -1};
    int cost_greedy[5] = {10, 10, 14, 14, -1};
    for (int i = 0; i < 5; i++) {
        GridMap ms = map_scenario_6x6(i);
        SearchState sa, sk, sg;
        search_init(&sa, &ms, ALG_ASTAR, false, 1.0f, BUG_NONE); search_run_all(&sa);
        search_init(&sk, &ms, ALG_DIJKSTRA, false, 1.0f, BUG_NONE); search_run_all(&sk);
        search_init(&sg, &ms, ALG_GREEDY, false, 1.0f, BUG_NONE); search_run_all(&sg);
        if (i < 4) {
            assert(sa.found && (int)roundf(sa.final_cost) == cost_astar[i]);
            assert(sg.found && (int)roundf(sg.final_cost) == cost_greedy[i]);
        } else {
            assert(!sa.found && !sk.found && !sg.found);
        }
        assert(sa.expanded_count == exp_astar[i]);
        assert(sk.expanded_count == exp_dijk[i]);
        printf("[PASS] Scenario %d (%s): A* exp=%d cost=%.0f | Dijk exp=%d | Greedy cost=%.0f\n",
               i+1, map_scenario_name(i), sa.expanded_count, sa.found ? sa.final_cost : -1.0f,
               sk.expanded_count, sg.found ? sg.final_cost : -1.0f);
    }

    // 4. Bug Clinic cases
    GridMap mb0 = map_bug_case(0);
    search_init(&st, &mb0, ALG_ASTAR, false, 1.0f, BUG_NEG_WRAP); search_run_all(&st);
    assert(st.found && (int)roundf(st.final_cost) == 1); // Teleported across wall!
    search_init(&st, &mb0, ALG_ASTAR, false, 1.0f, BUG_NONE); search_run_all(&st);
    assert(!st.found); // Wall actually separates Start & Goal!
    printf("[PASS] Bug 0 (Neg Wrap): buggy teleports cost=1, fixed correctly blocked\n");

    GridMap mb1 = map_bug_case(1);
    search_init(&st, &mb1, ALG_ASTAR, false, 1.0f, BUG_NO_CLOSED); search_run_all(&st);
    assert(st.infinite_loop_hit && st.expanded_count == 120);
    printf("[PASS] Bug 1 (No Closed): triggers infinite loop cap (120)\n");

    GridMap mb2 = map_bug_case(2);
    search_init(&st, &mb2, ALG_ASTAR, false, 1.0f, BUG_NO_REVERSE); search_run_all(&st);
    assert(st.found && st.path[0].r == mb2.goal.r && st.path[0].c == mb2.goal.c);
    printf("[PASS] Bug 2 (No Reverse): starts at Goal (%d,%d)\n", st.path[0].r, st.path[0].c);

    GridMap mb3 = map_bug_case(3);
    search_init(&st, &mb3, ALG_ASTAR, false, 1.0f, BUG_GREEDY_F); search_run_all(&st);
    assert(st.found && (int)roundf(st.final_cost) == 14);
    printf("[PASS] Bug 3 (Greedy f=h): suboptimal cost=14 (vs 10 optimal)\n");

    // 5. Terrain 8x10 (storm cost=3) 4-dir vs 8-dir
    GridMap mt = map_terrain_8x10();
    search_init(&st, &mt, ALG_ASTAR, false, 1.0f, BUG_NONE); search_run_all(&st);
    assert(st.found);
    printf("[PASS] Terrain 8x10 4-dir: cost=%.1f, expanded=%d\n", st.final_cost, st.expanded_count);
    search_init(&st, &mt, ALG_ASTAR, true, 1.0f, BUG_NONE); search_run_all(&st);
    assert(st.found);
    printf("[PASS] Terrain 8x10 8-dir: cost=%.2f, expanded=%d\n", st.final_cost, st.expanded_count);

    printf("ALL SAILOR STAR ENGINE TESTS PASSED!\n");
    return 0;
}
