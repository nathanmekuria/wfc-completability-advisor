#include "wfc.h"

extern const char *advisor_path;
extern double time_cap;
extern long max_builds;
long n_builds, n_contradictions;

static int is_mode(const char *mode, const char *a, const char *b) {
    return !strcmp(mode, a) || (b && !strcmp(mode, b));
}

static void prepare(const char *mode) {
    int needs_advisor = is_mode(mode, "adv", "advrej") || is_mode(mode, "smc", "advsearch");
    if (needs_advisor) {
        if (!advisor_path) { fprintf(stderr, "this mode needs mlp=PATH\n"); exit(1); }
        load_advisor(advisor_path);
    } else {
        win_cols = win_left + win_right;
        n_features = TILE_ROWS * win_cols * N_CHANNELS;
        n_hidden = 1;
    }
    cols = width - 1;
    features = malloc(sizeof(float) * n_features);
    hidden = malloc(sizeof(float) * 256);
    grid_empty = malloc(TILE_ROWS * width);
    grid_solid = malloc(TILE_ROWS * width);
    grid_occupy = malloc(TILE_ROWS * width);
    if (!build_initial_wave()) { fprintf(stderr, "initial wave contradiction\n"); exit(1); }
    if (is_mode(mode, "smc", NULL)) smc_allocate();
}

static int build_mode(const char *mode) {
    if (is_mode(mode, "adv", "advrej") || is_mode(mode, "smc", "advsearch")) return MODE_ADVISOR;
    return is_mode(mode, "rule", "rulerej") ? MODE_RULE : MODE_PLAIN;
}

static int retries(const char *mode) {
    return is_mode(mode, "reject", "advrej") || is_mode(mode, "rulerej", NULL);
}

static int repeated_builds(const char *mode, int n, double t0, int *furthest) {
    int data_mode = is_mode(mode, "data", NULL), retry = retries(mode), ok = 0;
    while (1) {
        n_builds++;
        if (!build(build_mode(mode), data_mode)) {
            n_contradictions++;
            if (data_mode) { n_builds--; continue; }
        } else {
            ok = check_state(furthest);
        }
        if (data_mode) { write_samples(n, ok, *furthest); return ok; }
        if (!retry || ok) return ok;
        if (n_builds >= max_builds || wall_seconds() - t0 > time_cap) return ok;
    }
}

static int generate(const char *mode, int n, long seed, double t0, int *furthest) {
    if (is_mode(mode, "smc", NULL)) {
        int pick = smc_batch((u64)seed * 0x2545F4914F6CDD1DULL + 12345, &smc_ess, &smc_ok);
        n_builds = n_particles;
        if (pick >= 0) *furthest = smc_activate(pick);
        return pick >= 0;
    }
    if (is_mode(mode, "search", "advsearch")) {
        search_mode = is_mode(mode, "advsearch", NULL) ? MODE_ADVISOR : MODE_PLAIN;
        n_builds = 1;
        int ok = search_build(time_cap, t0);
        if (ok) check_state(furthest);
        return ok;
    }
    return repeated_builds(mode, n, t0, furthest);
}

int main(int argc, char **argv) {
    if (argc < 7) { fprintf(stderr, "usage: wfc MODEL MODE WIDTH N SEED OUT [key=value ...]\n"); return 1; }
    load_model(argv[1]);
    const char *mode = argv[2];
    if (is_mode(mode, "check", NULL)) return run_check_mode(argc, argv);
    width = atoi(argv[3]);
    int count = atoi(argv[4]);
    long seed0 = atol(argv[5]);
    parse_options(argc, argv);
    prepare(mode);
    open_outputs(argv[6], is_mode(mode, "data", NULL));
    int retry = retries(mode);
    for (int n = 0; n < count; n++) {
        seed_random((u64)(seed0 + n));
        double t0 = wall_seconds(), c0 = cpu_seconds();
        run_index = n;
        n_decisions = n_scored = n_backtracks = n_restarts = n_checks = n_prunes = 0;
        n_builds = n_contradictions = 0;
        smc_ess = 0; smc_ok = 0;
        int furthest = 0, ok = generate(mode, n, seed0 + n, t0, &furthest);
        write_stats(n, seed0 + n, ok, furthest, wall_seconds() - t0, cpu_seconds() - c0);
        if (!is_mode(mode, "data", NULL) && (ok || !retry)) write_level(n, ok);
        if (is_mode(mode, "smc", NULL)) smc_restore_globals();
    }
    close_outputs();
    return 0;
}
