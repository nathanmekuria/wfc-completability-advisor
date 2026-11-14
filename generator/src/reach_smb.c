#include "wfc.h"

#define JUMP_STATES 121

static unsigned char *seen;
static int *queue;
static size_t capacity;
static int queue_tail, grid_w;
static const unsigned char *empty_at, *solid_at;

static int is_empty(int y, int x) { return empty_at[y * grid_w + x]; }
static int is_ground(int y, int x) { return solid_at[y * grid_w + x]; }

static void push(int x, int y, int jump_state) {
    size_t key = (size_t)(x * TILE_ROWS + y) * JUMP_STATES + jump_state;
    if (seen[key]) return;
    seen[key] = 1;
    queue[queue_tail++] = (int)key;
}

static void continue_jump(int x, int y, int s, int max_x) {
    int j = (s - 1) / 24, i = ((s - 1) % 24) / 2, d = ((s - 1) % 2) ? 1 : -1, next = i + 1;
    if (next >= jump_len[j]) return;
    int tx = x + d * jump_dx[j][next], ty = y + jump_dy[j][next];
    if (tx < 0 || tx > max_x) return;
    if (ty < 0) ty = 0;
    if (is_empty(ty, tx)) push(tx, ty, 1 + j * 24 + next * 2 + (d > 0));
}

static void moves_on_ground(int x, int y, int max_x) {
    if (x + 1 <= max_x && is_empty(y, x + 1)) push(x + 1, y, 0);
    if (x - 1 >= 0 && is_empty(y, x - 1)) push(x - 1, y, 0);
    for (int j = 0; j < n_jumps; j++) {
        int dx = jump_dx[j][0], ty = y + jump_dy[j][0];
        if (ty < 0) continue;
        if (x + dx <= max_x && is_empty(ty, x + dx)) push(x + dx, ty, 1 + j * 24 + 1);
        if (x - dx >= 0 && is_empty(ty, x - dx)) push(x - dx, ty, 1 + j * 24 + 0);
    }
}

static void moves_falling(int x, int y, int max_x, int max_y) {
    push(x, y + 1, 0);
    if (x + 1 <= max_x && is_empty(y + 1, x + 1)) push(x + 1, y + 1, 0);
    if (x - 1 >= 0 && is_empty(y + 1, x - 1)) push(x - 1, y + 1, 0);
    if (y + 2 > max_y) return;
    if (x + 1 <= max_x && is_empty(y + 2, x + 1)) push(x + 1, y + 2, 0);
    if (x - 1 >= 0 && is_empty(y + 2, x - 1)) push(x - 1, y + 2, 0);
}

int reach_smb(const unsigned char *empty, const unsigned char *solid, int w, int *furthest) {
    int max_x = w - 1, max_y = TILE_ROWS - 1, head = 0, best = 0;
    size_t total = (size_t)w * TILE_ROWS * JUMP_STATES;
    if (total > capacity) {
        free(seen); free(queue);
        seen = malloc(total);
        queue = malloc(sizeof(int) * total);
        capacity = total;
    }
    memset(seen, 0, total);
    empty_at = empty; solid_at = solid; grid_w = w; queue_tail = 0;
    push(2, 2, 0);
    while (head < queue_tail) {
        int key = queue[head++];
        int s = key % JUMP_STATES, xy = key / JUMP_STATES, y = xy % TILE_ROWS, x = xy / TILE_ROWS;
        if (x > best) best = x;
        if (x == max_x) { *furthest = max_x; return 1; }
        if (y + 1 > max_y) continue;
        if (s != 0) continue_jump(x, y, s, max_x);
        if (is_ground(y + 1, x)) moves_on_ground(x, y, max_x);
        if (is_empty(y + 1, x)) moves_falling(x, y, max_x, max_y);
    }
    *furthest = best;
    return 0;
}
