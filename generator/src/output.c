#include "wfc.h"

static FILE *stats_file, *levels_file;

static FILE *open_with_suffix(const char *prefix, const char *suffix, const char *mode) {
    char path[1024];
    snprintf(path, sizeof path, "%s.%s", prefix, suffix);
    FILE *f = fopen(path, mode);
    if (!f) { perror(path); exit(1); }
    return f;
}

void open_outputs(const char *prefix, int data_mode) {
    stats_file = open_with_suffix(prefix, "jsonl", "w");
    if (!data_mode) { levels_file = open_with_suffix(prefix, "levels", "w"); return; }
    data_file = open_with_suffix(prefix, "bin", "wb");
    rollout_file = open_with_suffix(prefix, "roll", "wb");
    int slots = sample_other + sample_bottom;
    sample_features = malloc((size_t)slots * n_features);
    sample_col = malloc(sizeof(int) * slots);
    sample_row = malloc(sizeof(int) * slots);
    sample_progress = malloc(sizeof(float) * slots);
    sample_valid = calloc(slots, sizeof(int));
    sample_pass = calloc(slots, sizeof(int));
}

void write_stats(int n, long seed, int ok, int furthest, double dt, double dc) {
    extern long n_builds, n_contradictions;
    fprintf(stats_file, "{\"i\":%d,\"seed\":%ld,\"ok\":%d,\"maxx\":%d,\"builds\":%ld,\"contra\":%ld,"
            "\"time\":%.6f,\"cpu\":%.6f,\"decisions\":%ld,\"scored\":%ld,\"back\":%ld,\"restarts\":%ld,"
            "\"checks\":%ld,\"prunes\":%ld,\"ess\":%.4f,\"nok\":%d}\n",
            n, seed, ok, furthest, n_builds, n_contradictions, dt, dc, n_decisions, n_scored, n_backtracks,
            n_restarts, n_checks, n_prunes, smc_ess, smc_ok);
    fflush(stats_file);
}

void write_level(int n, int ok) {
    if (!levels_file) return;
    int full = count_decided() == n_cells;
    fprintf(levels_file, "#%d %d\n", n, ok && full ? 1 : (full ? 0 : -1));
    if (full)
        for (int tr = 0; tr < TILE_ROWS; tr++) {
            for (int tc = 0; tc < width; tc++) fputc(tile_char(tr, tc), levels_file);
            fputc('\n', levels_file);
        }
    fflush(levels_file);
}

void write_samples(int n, int ok, int furthest) {
    if (sibling_mode) return;
    for (int k = 0; k < sample_other + sample_bottom; k++) {
        int bottom = k >= sample_other;
        if (bottom ? k - sample_other >= n_sampled_bottom : k >= n_sampled_other) continue;
        int32_t header[5] = { n, sample_col[k], sample_row[k], ok, furthest };
        int32_t outcome[2] = { bottom ? sample_valid[k] : 0, bottom ? sample_pass[k] : 0 };
        fwrite(header, 4, 5, data_file);
        fwrite(&sample_progress[k], 4, 1, data_file);
        fwrite(sample_features + (size_t)k * n_features, 1, n_features, data_file);
        fwrite(outcome, 4, 2, rollout_file);
    }
}

void close_outputs(void) {
    fclose(stats_file);
    if (levels_file) fclose(levels_file);
    if (data_file) fclose(data_file);
    if (rollout_file) fclose(rollout_file);
}
