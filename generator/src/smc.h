typedef struct {
    u64 *wave;
    int *options;
    double *entropy, *noise;
    float *share;
    u64 rng;
    double log_weight, log_twist;
    int done, ok, furthest;
} Particle;

extern Particle *particles, *spare;
void particle_copy(Particle *dst, const Particle *src);
void particle_activate(Particle *p);
void particle_step(Particle *p);
