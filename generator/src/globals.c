#include "wfc.h"

int n_patterns, n_words;
double *row_weight, *row_wlogw;
char (*pattern_tiles)[4];
u64 *row_allowed, *start_allowed, *compatible;
u64 can_empty_mask[4][MAX_WORDS], can_solid_mask[4][MAX_WORDS], can_occupy_mask[4][MAX_WORDS];
int n_jumps, jump_len[MAX_JUMPS], jump_dx[MAX_JUMPS][32], jump_dy[MAX_JUMPS][32];
int is_solid[256], is_occupiable[256];
unsigned char solid_bits[512];
u64 rng_state;

int win_left = 8, win_right = 8, win_cols, n_features, n_hidden;
float *mlp_w1, *mlp_b1, *mlp_w2, mlp_b2;
float *features, *hidden;

int width, cols, n_cells;
u64 *wave, *wave_init;
int *n_options, *n_options_init;
double *entropy, *entropy_init, *noise;
float *solid_share, *solid_share_init;
int *trail_cell, trail_len, trail_cap;
u64 *trail_mask;
int *stack, stack_len;
unsigned char *grid_empty, *grid_solid, *grid_occupy;

double lambda_ = 8, twist_lambda = -1;
int scored_rows = PATTERN_ROWS, max_flat_run = 0, n_rollouts = 0, sibling_mode = 0;
int sample_other = 10, sample_bottom = 0, bottom_rows = 3;
double sample_prob = 0.12;
int n_particles = 8, resample_every = 20, check_every = 10, search_mode = MODE_PLAIN;
long max_backtracks = 3000;
long n_decisions, n_scored, n_backtracks, n_restarts, n_checks, n_prunes;
double smc_ess;
int smc_ok;

int run_index, n_siblings;
FILE *data_file, *rollout_file;
unsigned char *sample_features;
int *sample_col, *sample_row, *sample_valid, *sample_pass;
float *sample_progress;
int n_sampled_other, n_sampled_bottom;
