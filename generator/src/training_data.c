#include "wfc.h"

int group_features(int cell, int pattern, unsigned char *out, int with_rollouts, int *n_valid, int *n_pass) {
    u64 group[MAX_WORDS];
    int layout = layout_of(pattern), p;
    for (int w = 0; w < n_words; w++) group[w] = 0;
    FOR_EACH_PATTERN(cell_mask(cell), p)
        if (layout_of(p) == layout) group[p / 64] |= 1ULL << (p % 64);
    int mark = trail_len;
    set_mask(cell, group);
    stack[stack_len++] = cell;
    int ok = propagate();
    if (ok) {
        window_features(cell_col(cell));
        encode_features(out);
    }
    *n_valid = 0;
    *n_pass = 0;
    if (ok && with_rollouts && n_rollouts > 0) rollouts(cell_col(cell), n_valid, n_pass);
    undo_to(mark);
    stack_len = 0;
    return ok;
}

static long seen_other, seen_bottom;

void start_sampling(void) {
    n_sampled_other = n_sampled_bottom = 0;
    seen_other = seen_bottom = 0;
    n_siblings = 0;
}

static int reservoir_slot(int row) {
    int slot = -1;
    if (row >= PATTERN_ROWS - bottom_rows) {
        if (n_rollouts > 0) {
            if (n_sampled_bottom < sample_bottom && uniform() < sample_prob) slot = sample_other + n_sampled_bottom++;
        } else if (n_sampled_bottom < sample_bottom) {
            slot = sample_other + n_sampled_bottom++;
        } else {
            long j = next_random() % (seen_bottom + 1);
            if (j < sample_bottom) slot = sample_other + (int)j;
        }
        seen_bottom++;
        return slot;
    }
    if (n_sampled_other < sample_other) slot = n_sampled_other++;
    else {
        long j = next_random() % (seen_other + 1);
        if (j < sample_other) slot = (int)j;
    }
    seen_other++;
    return slot;
}

void sample_decision(int cell, int pattern) {
    if (sibling_mode) {
        if (cell_row(cell) >= PATTERN_ROWS - bottom_rows && n_siblings < sample_bottom && uniform() < sample_prob)
            sibling_records(cell);
        return;
    }
    int slot = reservoir_slot(cell_row(cell));
    if (slot < 0) return;
    sample_col[slot] = cell_col(cell);
    sample_row[slot] = cell_row(cell);
    sample_progress[slot] = (float)count_decided() / n_cells;
    group_features(cell, pattern, sample_features + (size_t)slot * n_features, slot >= sample_other,
                   &sample_valid[slot], &sample_pass[slot]);
}
