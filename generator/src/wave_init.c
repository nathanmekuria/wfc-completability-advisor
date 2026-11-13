#include "wfc.h"

static void allocate_wave(void) {
    n_cells = PATTERN_ROWS * cols;
    wave = realloc(wave, 8 * (size_t)n_cells * n_words);
    wave_init = realloc(wave_init, 8 * (size_t)n_cells * n_words);
    n_options = realloc(n_options, sizeof(int) * n_cells);
    n_options_init = realloc(n_options_init, sizeof(int) * n_cells);
    entropy = realloc(entropy, sizeof(double) * n_cells);
    entropy_init = realloc(entropy_init, sizeof(double) * n_cells);
    noise = realloc(noise, sizeof(double) * n_cells);
    stack = realloc(stack, sizeof(int) * n_cells * 8);
    solid_share = realloc(solid_share, sizeof(float) * n_cells * 4);
    solid_share_init = realloc(solid_share_init, sizeof(float) * n_cells * 4);
}

static void copy_wave(u64 *dst_wave, int *dst_options, double *dst_entropy, float *dst_share,
                      const u64 *src_wave, const int *src_options, const double *src_entropy, const float *src_share) {
    memcpy(dst_wave, src_wave, 8 * (size_t)n_cells * n_words);
    memcpy(dst_options, src_options, sizeof(int) * n_cells);
    memcpy(dst_entropy, src_entropy, sizeof(double) * n_cells);
    memcpy(dst_share, src_share, sizeof(float) * n_cells * 4);
}

int build_initial_wave(void) {
    allocate_wave();
    for (int r = 0; r < PATTERN_ROWS; r++)
        for (int c = 0; c < cols; c++) {
            int cell = r * cols + c;
            u64 *m = cell_mask(cell);
            for (int w = 0; w < n_words; w++)
                m[w] = row_allowed[r * n_words + w] & (c < 3 ? start_allowed[(r * 3 + c) * n_words + w] : ~0ULL);
            recompute_cell(cell);
        }
    trail_len = 0;
    stack_len = 0;
    for (int i = 0; i < n_cells; i++) stack[stack_len++] = i;
    if (!propagate()) return 0;
    for (int i = 0; i < n_cells; i++)
        if (n_options[i] == 0) return 0;
    copy_wave(wave_init, n_options_init, entropy_init, solid_share_init, wave, n_options, entropy, solid_share);
    trail_len = 0;
    return 1;
}

void reset_wave(void) {
    copy_wave(wave, n_options, entropy, solid_share, wave_init, n_options_init, entropy_init, solid_share_init);
    for (int i = 0; i < n_cells; i++) noise[i] = uniform() * 1e-6;
    trail_len = 0;
    stack_len = 0;
}

int select_cell(void) {
    int best = -1;
    double best_value = 1e300;
    for (int i = 0; i < n_cells; i++) {
        if (n_options[i] <= 1) continue;
        double v = entropy[i] + noise[i];
        if (v < best_value) { best_value = v; best = i; }
    }
    return best;
}

int count_decided(void) {
    int n = 0;
    for (int i = 0; i < n_cells; i++) n += n_options[i] == 1;
    return n;
}
