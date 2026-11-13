extern int n_patterns, n_words;
extern double *row_weight, *row_wlogw;
extern char (*pattern_tiles)[4];
extern u64 *row_allowed, *start_allowed, *compatible;
extern u64 can_empty_mask[4][MAX_WORDS], can_solid_mask[4][MAX_WORDS], can_occupy_mask[4][MAX_WORDS];
extern int n_jumps, jump_len[MAX_JUMPS], jump_dx[MAX_JUMPS][32], jump_dy[MAX_JUMPS][32];
extern int is_solid[256], is_occupiable[256];
extern unsigned char solid_bits[512];
extern u64 rng_state;

extern int win_left, win_right, win_cols, n_features, n_hidden;
extern float *mlp_w1, *mlp_b1, *mlp_w2, mlp_b2;
extern float *features, *hidden;

extern int width, cols, n_cells;
extern u64 *wave, *wave_init;
extern int *n_options, *n_options_init;
extern double *entropy, *entropy_init, *noise;
extern float *solid_share, *solid_share_init;
extern int *trail_cell, trail_len, trail_cap;
extern u64 *trail_mask;
extern int *stack, stack_len;
extern unsigned char *grid_empty, *grid_solid, *grid_occupy;

extern double lambda_, twist_lambda;
extern int scored_rows, max_flat_run, n_rollouts, sibling_mode;
extern int sample_other, sample_bottom, bottom_rows;
extern double sample_prob;
extern int n_particles, resample_every, check_every, search_mode;
extern long max_backtracks;
extern long n_decisions, n_scored, n_backtracks, n_restarts, n_checks, n_prunes;
extern double smc_ess;
extern int smc_ok;

extern int run_index, n_siblings;
extern FILE *data_file, *rollout_file;
extern unsigned char *sample_features;
extern int *sample_col, *sample_row, *sample_valid, *sample_pass;
extern float *sample_progress;
extern int n_sampled_other, n_sampled_bottom;
