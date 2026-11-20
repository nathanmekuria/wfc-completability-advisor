#include "wfc.h"

static void write_sibling(int col, int row, float progress, const unsigned char *x) {
    int n_valid, n_pass;
    rollouts(col, &n_valid, &n_pass);
    int32_t header[5] = { run_index, col, row, -1, -1 };
    int32_t outcome[2] = { n_valid, n_pass };
    fwrite(header, 4, 5, data_file);
    fwrite(&progress, 4, 1, data_file);
    fwrite(x, 1, n_features, data_file);
    fwrite(outcome, 4, 2, rollout_file);
}

void sibling_records(int cell) {
    static u64 groups[N_LAYOUTS][MAX_WORDS];
    static unsigned char *x;
    int used[N_LAYOUTS];
    if (group_by_layout(cell, groups, used) < 2) return;
    if (!x) x = malloc(n_features);
    float progress = (float)count_decided() / n_cells;
    for (int g = 0; g < N_LAYOUTS; g++) {
        if (!used[g]) continue;
        int mark = trail_len;
        set_mask(cell, groups[g]);
        stack[stack_len++] = cell;
        if (propagate()) {
            window_features(cell_col(cell));
            encode_features(x);
            write_sibling(cell_col(cell), cell_row(cell), progress, x);
        }
        undo_to(mark);
        stack_len = 0;
    }
    n_siblings++;
}
