#include "wfc.h"

static double rule_factor(int row, int pattern) {
    int gap_below = !is_solid[(unsigned char)pattern_tiles[pattern][2]] ||
                    !is_solid[(unsigned char)pattern_tiles[pattern][3]];
    return row == PATTERN_ROWS - 1 && gap_below ? pow(0.5, lambda_) : 1.0;
}

int choose(int cell, int mode) {
    static double weights[512];
    static int ids[512];
    double total = 0;
    int row = cell_row(cell), n = 0, p;
    FOR_EACH_PATTERN(cell_mask(cell), p) {
        double w = row_weight[row * n_patterns + p];
        if (mode == MODE_RULE) w *= rule_factor(row, p);
        ids[n] = p;
        weights[n] = w;
        total += w;
        n++;
    }
    if (total <= 0) return ids[next_random() % n];
    double u = uniform() * total;
    for (int k = 0; k < n; k++) {
        u -= weights[k];
        if (u <= 0) return ids[k];
    }
    return ids[n - 1];
}
