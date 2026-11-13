#include "wfc.h"

void recompute_cell(int cell) {
    const double *weight = row_weight + cell_row(cell) * n_patterns;
    const double *wlogw = row_wlogw + cell_row(cell) * n_patterns;
    double sum = 0, sum_wlogw = 0, solid[4] = {0, 0, 0, 0};
    int n = 0, p;
    FOR_EACH_PATTERN(cell_mask(cell), p) {
        double v = weight[p] > 0 ? weight[p] : 1e-3;
        sum += v;
        sum_wlogw += wlogw[p];
        for (int k = 0; k < 4; k++)
            if (solid_bits[p] & (1 << k)) solid[k] += v;
        n++;
    }
    n_options[cell] = n;
    entropy[cell] = n > 1 ? log(sum) - sum_wlogw / sum : 0;
    for (int k = 0; k < 4; k++) solid_share[(size_t)cell * 4 + k] = sum > 0 ? (float)(solid[k] / sum) : 0.f;
}

static void trail_push(int cell) {
    if (trail_len == trail_cap) {
        trail_cap = trail_cap ? trail_cap * 2 : 4096;
        trail_cell = realloc(trail_cell, sizeof(int) * trail_cap);
        trail_mask = realloc(trail_mask, 8 * (size_t)trail_cap * n_words);
    }
    trail_cell[trail_len] = cell;
    memcpy(trail_mask + (size_t)trail_len * n_words, cell_mask(cell), 8 * n_words);
    trail_len++;
}

void undo_to(int trail_mark) {
    while (trail_len > trail_mark) {
        trail_len--;
        int cell = trail_cell[trail_len];
        memcpy(cell_mask(cell), trail_mask + (size_t)trail_len * n_words, 8 * n_words);
        recompute_cell(cell);
    }
}

void set_mask(int cell, const u64 *mask) {
    trail_push(cell);
    memcpy(cell_mask(cell), mask, 8 * n_words);
    recompute_cell(cell);
}

void set_single(int cell, int pattern) {
    u64 one[MAX_WORDS];
    memset(one, 0, 8 * n_words);
    one[pattern / 64] = 1ULL << (pattern % 64);
    set_mask(cell, one);
    stack[stack_len++] = cell;
}

static int neighbour(int cell, int direction) {
    int r = cell_row(cell), c = cell_col(cell);
    if (direction == 0) c++;
    else if (direction == 1) c--;
    else if (direction == 2) r++;
    else r--;
    if (r < 0 || r >= PATTERN_ROWS || c < 0 || c >= cols) return -1;
    return r * cols + c;
}

static int narrow(int from, int to, int direction) {
    u64 support[MAX_WORDS], next[MAX_WORDS];
    int p, changed = 0, any = 0;
    memset(support, 0, 8 * n_words);
    FOR_EACH_PATTERN(cell_mask(from), p) {
        const u64 *ok = compatible + ((size_t)direction * n_patterns + p) * n_words;
        for (int k = 0; k < n_words; k++) support[k] |= ok[k];
    }
    u64 *current = cell_mask(to);
    for (int k = 0; k < n_words; k++) {
        next[k] = current[k] & support[k];
        if (next[k] != current[k]) changed = 1;
        if (next[k]) any = 1;
    }
    if (!changed) return 1;
    set_mask(to, next);
    if (!any) return 0;
    stack[stack_len++] = to;
    return 1;
}

int propagate(void) {
    while (stack_len) {
        int cell = stack[--stack_len];
        for (int d = 0; d < 4; d++) {
            int other = neighbour(cell, d);
            if (other >= 0 && !narrow(cell, other, d)) { stack_len = 0; return 0; }
        }
    }
    return 1;
}
