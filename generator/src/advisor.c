#include "wfc.h"

static void read_floats(FILE *f, float *dst, int n) {
    for (int i = 0; i < n; i++)
        if (fscanf(f, "%f", &dst[i]) != 1) { fprintf(stderr, "bad advisor file\n"); exit(1); }
}

void load_advisor(const char *path) {
    FILE *f = fopen(path, "r");
    if (!f) { perror(path); exit(1); }
    if (fscanf(f, "%d %d %d %d", &win_left, &win_right, &n_features, &n_hidden) != 4) exit(1);
    win_cols = win_left + win_right;
    if (n_features != TILE_ROWS * win_cols * N_CHANNELS) {
        fprintf(stderr, "advisor window does not match this game\n");
        exit(1);
    }
    mlp_w1 = malloc(sizeof(float) * n_features * n_hidden);
    mlp_b1 = malloc(sizeof(float) * n_hidden);
    mlp_w2 = malloc(sizeof(float) * n_hidden);
    read_floats(f, mlp_w1, n_features * n_hidden);
    read_floats(f, mlp_b1, n_hidden);
    read_floats(f, mlp_w2, n_hidden);
    read_floats(f, &mlp_b2, 1);
    fclose(f);
}

double advisor_output(const float *hidden_layer) {
    double z = mlp_b2;
    for (int q = 0; q < n_hidden; q++)
        if (hidden_layer[q] > 0) z += hidden_layer[q] * mlp_w2[q];
    return 1.0 / (1.0 + exp(-z));
}

void hidden_from_features(void) {
    for (int h = 0; h < n_hidden; h++) hidden[h] = mlp_b1[h];
    for (int f = 0; f < n_features; f++) {
        if (features[f] == 0) continue;
        const float *w = mlp_w1 + (size_t)f * n_hidden;
        float v = features[f];
        for (int h = 0; h < n_hidden; h++) hidden[h] += v * w[h];
    }
}

void window_features(int col) {
    for (int k = 0; k < win_cols; k++) {
        int tc = col - win_left + k;
        for (int tr = 0; tr < TILE_ROWS; tr++) {
            float *x = features + (tr * win_cols + k) * N_CHANNELS;
            if (tc < 0 || tc >= width) {
                x[0] = 0; x[1] = 0; x[2] = 1; x[3] = 0;
                continue;
            }
            int can_empty, can_solid;
            tile_flags(tr, tc, &can_empty, &can_solid);
#ifdef GAME_KI
            can_empty = tile_can_occupy(tr, tc);
#endif
            int cell, offset;
            tile_position(tr, tc, &cell, &offset);
            x[0] = can_empty; x[1] = can_solid; x[2] = 0;
            x[3] = solid_share[(size_t)cell * 4 + offset];
        }
    }
}

void encode_features(unsigned char *out) {
    for (int f = 0; f < n_features; f++)
        out[f] = (f % N_CHANNELS == 3) ? (unsigned char)lrintf(features[f] * 255.f) : (unsigned char)features[f];
}

int layout_of(int pattern) {
    int s = 0;
    for (int k = 0; k < 4; k++) s |= is_solid[(unsigned char)pattern_tiles[pattern][k]] << k;
#ifdef GAME_KI
    for (int k = 0; k < 4; k++) s |= is_occupiable[(unsigned char)pattern_tiles[pattern][k]] << (k + 4);
#endif
    return s;
}

int group_by_layout(int cell, u64 groups[][MAX_WORDS], int *used) {
    memset(groups, 0, sizeof(u64) * N_LAYOUTS * MAX_WORDS);
    memset(used, 0, sizeof(int) * N_LAYOUTS);
    int p, n = 0;
    FOR_EACH_PATTERN(cell_mask(cell), p) {
        int g = layout_of(p);
        groups[g][p / 64] |= 1ULL << (p % 64);
        if (!used[g]) n++;
        used[g] = 1;
    }
    return n;
}
