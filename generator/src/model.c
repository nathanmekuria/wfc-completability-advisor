#include "wfc.h"

static FILE *model_file;

static void fail(const char *what) {
    fprintf(stderr, "bad model file: %s\n", what);
    exit(1);
}

static int read_int(void) {
    int v;
    if (fscanf(model_file, "%d", &v) != 1) fail("integer");
    return v;
}

static void read_mask(u64 *mask) {
    for (int w = 0; w < n_words; w++) {
        unsigned long long x;
        if (fscanf(model_file, "%llx", &x) != 1) fail("mask");
        mask[w] = x;
    }
}

static void read_patterns(void) {
    row_weight = malloc(sizeof(double) * n_patterns * PATTERN_ROWS);
    row_wlogw = malloc(sizeof(double) * n_patterns * PATTERN_ROWS);
    pattern_tiles = malloc(4 * n_patterns);
    for (int p = 0; p < n_patterns; p++) {
        char hex[16];
        int total;
        if (fscanf(model_file, "%d %8s", &total, hex) != 2) fail("pattern");
        for (int r = 0; r < PATTERN_ROWS; r++) {
            int count = read_int();
            row_weight[r * n_patterns + p] = count;
            row_wlogw[r * n_patterns + p] = count > 0 ? count * log((double)count) : 0;
        }
        for (int k = 0; k < 4; k++) {
            unsigned v;
            sscanf(hex + 2 * k, "%2x", &v);
            pattern_tiles[p][k] = (char)v;
        }
    }
}

static void read_masks_and_jumps(void) {
    row_allowed = calloc(PATTERN_ROWS * n_words, 8);
    start_allowed = calloc(PATTERN_ROWS * 3 * n_words, 8);
    compatible = calloc(4 * n_patterns * n_words, 8);
    for (int r = 0; r < PATTERN_ROWS; r++) read_mask(row_allowed + r * n_words);
    for (int r = 0; r < PATTERN_ROWS; r++)
        for (int c = 0; c < 3; c++) read_mask(start_allowed + (r * 3 + c) * n_words);
    for (int d = 0; d < 4; d++)
        for (int p = 0; p < n_patterns; p++) read_mask(compatible + (d * n_patterns + p) * n_words);
    n_jumps = read_int();
    for (int j = 0; j < n_jumps; j++) {
        jump_len[j] = read_int();
        for (int i = 0; i < jump_len[j]; i++) {
            jump_dx[j][i] = read_int();
            jump_dy[j][i] = read_int();
        }
    }
}

static void classify_tiles(void) {
#ifdef GAME_KI
    const char *standable = "#DTMH", *occupiable = "-TM";
#else
    const char *standable = "XQS?Bb[]<>", *occupiable = NULL;
#endif
    for (const char *s = standable; *s; s++) is_solid[(unsigned char)*s] = 1;
    for (int ch = 0; ch < 256; ch++) is_occupiable[ch] = occupiable ? 0 : !is_solid[ch];
    if (occupiable)
        for (const char *s = occupiable; *s; s++) is_occupiable[(unsigned char)*s] = 1;
    for (int p = 0; p < n_patterns; p++) {
        solid_bits[p] = 0;
        for (int k = 0; k < 4; k++) {
            unsigned char tile = pattern_tiles[p][k];
            u64 bit = 1ULL << (p % 64);
            if (is_solid[tile]) solid_bits[p] |= 1 << k;
            if (is_solid[tile]) can_solid_mask[k][p / 64] |= bit;
            else can_empty_mask[k][p / 64] |= bit;
            if (is_occupiable[tile]) can_occupy_mask[k][p / 64] |= bit;
        }
    }
}

void load_model(const char *path) {
    model_file = fopen(path, "r");
    if (!model_file) { perror(path); exit(1); }
    if (fscanf(model_file, "%d %d", &n_patterns, &n_words) != 2) fail("header");
    read_patterns();
    read_masks_and_jumps();
    fclose(model_file);
    classify_tiles();
}
