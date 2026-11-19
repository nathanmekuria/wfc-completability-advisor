#include "wfc.h"

static void layout_scores(int cell, double *score) {
    static u64 groups[N_LAYOUTS][MAX_WORDS];
    int used[N_LAYOUTS];
    group_by_layout(cell, groups, used);
    for (int g = 0; g < N_LAYOUTS; g++) {
        if (!used[g]) continue;
        score[g] = pow(score_group(cell, groups[g]), lambda_);
        n_scored++;
    }
}

static double rule_factor(int row, int pattern) {
    int gap_below = !is_solid[(unsigned char)pattern_tiles[pattern][2]] ||
                    !is_solid[(unsigned char)pattern_tiles[pattern][3]];
    return row == PATTERN_ROWS - 1 && gap_below ? pow(0.5, lambda_) : 1.0;
}

int choose(int cell, int mode) {
    static double weights[512];
    static int ids[512];
    double score[N_LAYOUTS], total = 0;
    int row = cell_row(cell), n = 0, p;
    if (mode == MODE_ADVISOR) {
        if (row < PATTERN_ROWS - scored_rows)
            for (int g = 0; g < N_LAYOUTS; g++) score[g] = 1.0;
        else
            layout_scores(cell, score);
    }
    FOR_EACH_PATTERN(cell_mask(cell), p) {
        double w = row_weight[row * n_patterns + p];
        if (mode == MODE_ADVISOR) w *= score[layout_of(p)];
        else if (mode == MODE_RULE) w *= rule_factor(row, p);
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
