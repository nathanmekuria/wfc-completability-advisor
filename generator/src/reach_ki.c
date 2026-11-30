#include "wfc.h"

#ifdef GAME_KI
#define ARC_LEN 20
#define GOAL_ROWS 6

static unsigned short *seen, stamp;
static int *next_in_bucket, *bucket_head, head_cap, grid_w, max_y, current, n_states;
static size_t capacity;
static const unsigned char *fall_at, *stand_at, *occupy_at;

static int wrap(int x) { return ((x % TILE_ROWS) + TILE_ROWS) % TILE_ROWS; }
static int at(const unsigned char *grid, int y, int x) { return grid[(size_t)wrap(x) * grid_w + (max_y - y)]; }

static void push(int x, int y, int s) {
    size_t key = (size_t)(wrap(x) * grid_w + y) * n_states + s;
    if (seen[key] == stamp) return;
    seen[key] = stamp;
    next_in_bucket[key] = bucket_head[y];
    bucket_head[y] = (int)key;
    if (y < current) current = y;
}

static void prepare(int w) {
    size_t total = (size_t)w * TILE_ROWS * n_states;
    if (total > capacity) {
        free(seen); free(next_in_bucket);
        seen = calloc(total, 2);
        next_in_bucket = malloc(sizeof(int) * total);
        capacity = total;
        stamp = 0;
    }
    if (w > head_cap) { free(bucket_head); bucket_head = malloc(sizeof(int) * w); head_cap = w; }
    if (++stamp == 0) { memset(seen, 0, capacity * 2); stamp = 1; }
    for (int y = 0; y < w; y++) bucket_head[y] = -1;
}

static void expand(int x, int y, int s) {
    if (s != 0) {
        int j = (s - 1) / (ARC_LEN * 2), i = ((s - 1) % (ARC_LEN * 2)) / 2, d = ((s - 1) % 2) ? 1 : -1, n = i + 1;
        if (n < jump_len[j]) {
            int tx = x + d * jump_dx[j][n], ty = y + jump_dy[j][n];
            if (ty < 0) ty = 0;
            if (at(occupy_at, ty, tx)) push(tx, ty, 1 + (j * ARC_LEN + n) * 2 + (d > 0));
        }
    }
    if (at(stand_at, y + 1, x)) {
        if (at(occupy_at, y, x + 1)) push(x + 1, y, 0);
        if (at(occupy_at, y, x - 1)) push(x - 1, y, 0);
        for (int j = 0; j < n_jumps; j++) {
            int dx = jump_dx[j][0], ty = y + jump_dy[j][0];
            if (ty < 0) continue;
            if (at(occupy_at, ty, x + dx)) push(x + dx, ty, 1 + (j * ARC_LEN) * 2 + 1);
            if (at(occupy_at, ty, x - dx)) push(x - dx, ty, 1 + (j * ARC_LEN) * 2 + 0);
        }
    }
    if (at(fall_at, y + 1, x)) {
        push(x, y + 1, 0);
        if (at(occupy_at, y + 1, x + 1)) push(x + 1, y + 1, 0);
        if (at(occupy_at, y + 1, x - 1)) push(x - 1, y + 1, 0);
        if (y + 2 > max_y) return;
        if (at(occupy_at, y + 2, x + 1)) push(x + 1, y + 2, 0);
        if (at(occupy_at, y + 2, x - 1)) push(x - 1, y + 2, 0);
    }
}

int reach_ki(const unsigned char *fall, const unsigned char *stand, const unsigned char *occupy, int w, int *furthest) {
    fall_at = fall; stand_at = stand; occupy_at = occupy; grid_w = w;
    n_states = 1 + n_jumps * ARC_LEN * 2;
    max_y = w - 1;
    current = max_y;
    int highest = max_y;
    prepare(w);
    for (int x = 0; x < TILE_ROWS; x++)
        for (int t = 1; t <= 2 && t < w; t++)
            if (at(occupy_at, max_y - t, x) && at(stand_at, max_y - t + 1, x)) push(x, max_y - t, 0);
    while (1) {
        while (current <= max_y && bucket_head[current] < 0) current++;
        if (current > max_y) break;
        int key = bucket_head[current];
        bucket_head[current] = next_in_bucket[key];
        int s = key % n_states, xy = key / n_states, y = xy % w, x = xy / w;
        if (y < highest) highest = y;
        if (y < GOAL_ROWS) { *furthest = max_y; return 1; }
        if (y + 1 > max_y) continue;
        expand(x, y, s);
    }
    *furthest = max_y - highest;
    return 0;
}
#endif
