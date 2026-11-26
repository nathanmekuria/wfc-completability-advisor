#include "wfc.h"
#include "smc.h"

static double effective_size(const double *lw, int n) {
    double mx = -INFINITY, s = 0, s2 = 0;
    for (int k = 0; k < n; k++) if (lw[k] > mx) mx = lw[k];
    if (mx == -INFINITY) return 0;
    for (int k = 0; k < n; k++) {
        double w = exp(lw[k] - mx);
        s += w;
        s2 += w * w;
    }
    return s * s / s2;
}

static void start_particles(u64 master) {
    for (int k = 0; k < n_particles; k++) {
        Particle *p = &particles[k];
        particle_activate(p);
        rng_state = master * 0x9E3779B97F4A7C15ULL + (u64)k * 0xBF58476D1CE4E5B9ULL + 1;
        for (int j = 0; j < 8; j++) next_random();
        reset_wave();
        p->rng = rng_state;
        p->log_weight = 0; p->log_twist = 0; p->done = 0; p->ok = 0; p->furthest = 0;
    }
}

static u64 resample(const double *lw, u64 master, int round) {
    double mx = -INFINITY, cumulative[1024], s = 0;
    for (int k = 0; k < n_particles; k++) if (lw[k] > mx) mx = lw[k];
    for (int k = 0; k < n_particles; k++) { s += exp(lw[k] - mx); cumulative[k] = s; }
    rng_state = master;
    double u0 = uniform() / n_particles;
    master = next_random();
    int a = 0;
    for (int j = 0; j < n_particles; j++) {
        double u = (u0 + (double)j / n_particles) * s;
        while (cumulative[a] < u && a < n_particles - 1) a++;
        particle_copy(&spare[j], &particles[a]);
    }
    double mean = mx + log(s / n_particles);
    for (int j = 0; j < n_particles; j++) {
        Particle t = particles[j];
        particles[j] = spare[j];
        spare[j] = t;
        particles[j].log_weight = mean;
        particles[j].rng = master * 0xD1B54A32D192ED03ULL + (u64)j * 0x94D049BB133111EBULL + (u64)round + 7;
    }
    n_restarts++;
    return master;
}

static int advance_all(void) {
    int alive = 0;
    for (int k = 0; k < n_particles; k++) {
        Particle *p = &particles[k];
        if (p->done) continue;
        particle_activate(p);
        particle_step(p);
        p->rng = rng_state;
        if (!p->done) alive++;
    }
    return alive;
}

static int draw_final(const double *lw, u64 master) {
    double mx = -INFINITY, s = 0;
    for (int k = 0; k < n_particles; k++) if (lw[k] > mx) mx = lw[k];
    for (int k = 0; k < n_particles; k++) s += exp(lw[k] - mx);
    rng_state = master;
    double u = uniform() * s;
    for (int k = 0; k < n_particles; k++) {
        u -= exp(lw[k] - mx);
        if (u <= 0) return k;
    }
    for (int k = n_particles - 1; k >= 0; k--) if (lw[k] > -INFINITY) return k;
    return -1;
}

int smc_batch(u64 master, double *ess, int *n_ok) {
    double lw[1024];
    int round = 0;
    start_particles(master);
    while (advance_all()) {
        if (++round % resample_every) continue;
        for (int k = 0; k < n_particles; k++) lw[k] = particles[k].log_weight;
        double e = effective_size(lw, n_particles);
        if (e == 0) break;
        if (e < n_particles / 2.0) master = resample(lw, master, round);
    }
    *n_ok = 0;
    for (int k = 0; k < n_particles; k++) {
        lw[k] = particles[k].ok ? particles[k].log_weight - particles[k].log_twist : -INFINITY;
        *n_ok += particles[k].ok;
    }
    *ess = effective_size(lw, n_particles);
    return *ess == 0 ? -1 : draw_final(lw, master);
}
