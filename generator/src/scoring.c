#include "wfc.h"

double score_current(int col) {
    window_features(col);
    hidden_from_features();
    return advisor_output(hidden);
}

double score_group(int cell, const u64 *group) {
    int mark = trail_len;
    set_mask(cell, group);
    stack[stack_len++] = cell;
    if (!propagate()) {
        undo_to(mark);
        stack_len = 0;
        return 0.0;
    }
    double p = score_current(cell_col(cell));
    undo_to(mark);
    stack_len = 0;
    return p;
}

typedef struct {
    u64 *wave;
    int *options;
    double *entropy;
    float *share;
} Snapshot;

static Snapshot saved;

static void save_snapshot(void) {
    if (!saved.wave) {
        saved.wave = malloc(8 * (size_t)n_cells * n_words);
        saved.options = malloc(sizeof(int) * n_cells);
        saved.entropy = malloc(sizeof(double) * n_cells);
        saved.share = malloc(sizeof(float) * n_cells * 4);
    }
    memcpy(saved.wave, wave, 8 * (size_t)n_cells * n_words);
    memcpy(saved.options, n_options, sizeof(int) * n_cells);
    memcpy(saved.entropy, entropy, sizeof(double) * n_cells);
    memcpy(saved.share, solid_share, sizeof(float) * n_cells * 4);
}

static void restore_snapshot(void) {
    memcpy(wave, saved.wave, 8 * (size_t)n_cells * n_words);
    memcpy(n_options, saved.options, sizeof(int) * n_cells);
    memcpy(entropy, saved.entropy, sizeof(double) * n_cells);
    memcpy(solid_share, saved.share, sizeof(float) * n_cells * 4);
}

static int complete_plainly(void) {
    while (1) {
        int cell = select_cell();
        if (cell < 0) return 1;
        set_single(cell, choose(cell, MODE_PLAIN));
        if (!propagate()) return 0;
    }
}

void rollouts(int col, int *n_valid, int *n_pass) {
    save_snapshot();
    int mark = trail_len;
    *n_valid = 0;
    *n_pass = 0;
    for (int m = 0; m < n_rollouts; m++) {
        if (m) restore_snapshot();
        trail_len = mark;
        stack_len = 0;
        if (!complete_plainly()) continue;
        int furthest;
        int ok = check_state(&furthest);
        int first_unreachable = furthest + 1;
        if (ok || first_unreachable >= col + win_right) {
            (*n_valid)++;
            (*n_pass)++;
        } else if (first_unreachable >= col - win_left) {
            (*n_valid)++;
        }
    }
    restore_snapshot();
    trail_len = mark;
    stack_len = 0;
}
