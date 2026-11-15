#include "wfc.h"

const char *advisor_path;
double time_cap = 120;
long max_builds = 100000;

typedef struct {
    const char *key;
    char type;
    void *target;
} Option;

static void set_halves(int v) { win_left = win_right = v; }

void parse_options(int argc, char **argv) {
    static int half = -1;
    Option table[] = {
        {"lambda", 'd', &lambda_}, {"k", 'i', &check_every}, {"K", 'i', &sample_other},
        {"KB", 'i', &sample_bottom}, {"maxback", 'l', &max_backtracks}, {"cap", 'd', &time_cap},
        {"maxbuilds", 'l', &max_builds}, {"rows", 'i', &scored_rows}, {"half", 'i', &half},
        {"roll", 'i', &n_rollouts}, {"sib", 'i', &sibling_mode}, {"qb", 'd', &sample_prob},
        {"lampsi", 'd', &twist_lambda}, {"Kp", 'i', &n_particles}, {"rsint", 'i', &resample_every},
        {"cons", 'i', &max_flat_run}, {"kbrows", 'i', &bottom_rows}, {"mlp", 's', &advisor_path},
    };
    int n = sizeof table / sizeof table[0];
    for (int a = 7; a < argc; a++) {
        char *eq = strchr(argv[a], '=');
        if (!eq) continue;
        size_t key_len = eq - argv[a];
        for (int k = 0; k < n; k++) {
            if (strlen(table[k].key) != key_len || strncmp(argv[a], table[k].key, key_len)) continue;
            const char *v = eq + 1;
            if (table[k].type == 'd') *(double *)table[k].target = atof(v);
            else if (table[k].type == 'i') *(int *)table[k].target = atoi(v);
            else if (table[k].type == 'l') *(long *)table[k].target = atol(v);
            else *(const char **)table[k].target = v;
        }
    }
    if (half > 0) set_halves(half);
}
