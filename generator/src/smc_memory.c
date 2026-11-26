#include "wfc.h"
#include "smc.h"

static u64 *base_wave;
static int *base_options;
static double *base_entropy, *base_noise;
static float *base_share;

static void particle_allocate(Particle *p) {
    p->wave = malloc(8 * (size_t)n_cells * n_words);
    p->options = malloc(sizeof(int) * n_cells);
    p->entropy = malloc(sizeof(double) * n_cells);
    p->noise = malloc(sizeof(double) * n_cells);
    p->share = malloc(sizeof(float) * n_cells * 4);
}

void smc_allocate(void) {
    particles = calloc(n_particles, sizeof(Particle));
    spare = calloc(n_particles, sizeof(Particle));
    for (int k = 0; k < n_particles; k++) {
        particle_allocate(&particles[k]);
        particle_allocate(&spare[k]);
    }
    base_wave = wave; base_options = n_options; base_entropy = entropy; base_noise = noise; base_share = solid_share;
}

void smc_restore_globals(void) {
    wave = base_wave; n_options = base_options; entropy = base_entropy; noise = base_noise; solid_share = base_share;
}
