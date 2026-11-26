#include "wfc.h"
#include "smc.h"

Particle *particles, *spare;
void particle_copy(Particle *dst, const Particle *src) {
    memcpy(dst->wave, src->wave, 8 * (size_t)n_cells * n_words);
    memcpy(dst->options, src->options, sizeof(int) * n_cells);
    memcpy(dst->entropy, src->entropy, sizeof(double) * n_cells);
    memcpy(dst->noise, src->noise, sizeof(double) * n_cells);
    memcpy(dst->share, src->share, sizeof(float) * n_cells * 4);
    dst->rng = src->rng; dst->log_weight = src->log_weight; dst->log_twist = src->log_twist;
    dst->done = src->done; dst->ok = src->ok; dst->furthest = src->furthest;
}

void particle_activate(Particle *p) {
    wave = p->wave; n_options = p->options; entropy = p->entropy; noise = p->noise; solid_share = p->share;
    rng_state = p->rng;
}

static void particle_fail(Particle *p) {
    p->done = 1;
    p->ok = 0;
    p->log_weight = -INFINITY;
}

static int sample_index(const double *w, const int *ids, int n, double total) {
    double u = uniform() * total;
    for (int k = 0; k < n; k++) {
        u -= w[k];
        if (u <= 0) return ids[k];
    }
    return ids[n - 1];
}

void particle_step(Particle *pp) {
    static double weights[512];
    static int ids[512];
    static u64 groups[N_LAYOUTS][MAX_WORDS];
    int used[N_LAYOUTS], cell = select_cell(), n = 0, p;
    if (cell < 0) {
        pp->done = 1;
        pp->ok = check_state(&pp->furthest);
        if (!pp->ok) pp->log_weight = -INFINITY;
        return;
    }
    int row = cell_row(cell), scored = row >= PATTERN_ROWS - scored_rows;
    double total = 0, plain_total = 0, score[N_LAYOUTS], before = 1.0;
    if (scored) {
        group_by_layout(cell, groups, used);
        for (int g = 0; g < N_LAYOUTS; g++)
            if (used[g]) { score[g] = score_group(cell, groups[g]); n_scored++; }
        before = score_current(cell_col(cell));
    }
    FOR_EACH_PATTERN(cell_mask(cell), p) {
        double w = row_weight[row * n_patterns + p];
        plain_total += w;
        ids[n] = p;
        weights[n] = scored ? w * pow(score[layout_of(p)], lambda_) : w;
        total += weights[n++];
    }
    if (total <= 0) { particle_fail(pp); return; }
    int chosen = sample_index(weights, ids, n, total);
    if (scored) {
        double twist = twist_lambda < 0 ? lambda_ : twist_lambda, after = score[layout_of(chosen)];
        pp->log_weight += log(total / plain_total) + (twist - lambda_) * log(after) - twist * log(before);
        pp->log_twist += twist * (log(after) - log(before));
    }
    set_single(cell, chosen);
    n_decisions++;
    if (!propagate()) particle_fail(pp);
    trail_len = 0;
}

int smc_activate(int k) {
    particle_activate(&particles[k]);
    return particles[k].furthest;
}
