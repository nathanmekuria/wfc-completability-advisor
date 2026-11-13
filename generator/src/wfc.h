#ifndef WFC_H
#define WFC_H
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef uint64_t u64;

#ifndef TILE_ROWS
#define TILE_ROWS 14
#endif
#define PATTERN_ROWS (TILE_ROWS - 1)
#ifdef GAME_KI
#define N_LAYOUTS 256
#else
#define N_LAYOUTS 16
#endif
#define MAX_JUMPS 64
#define N_CHANNELS 4
#define MAX_WORDS 8

enum { MODE_PLAIN, MODE_ADVISOR, MODE_RULE };

#include "state.h"

static inline u64 next_random(void) {
    rng_state ^= rng_state >> 12;
    rng_state ^= rng_state << 25;
    rng_state ^= rng_state >> 27;
    return rng_state * 2685821657736338717ULL;
}
static inline double uniform(void) { return (next_random() >> 11) * (1.0 / 9007199254740992.0); }
static inline int lowest_bit(u64 x) { return __builtin_ctzll(x); }
static inline int cell_row(int cell) { return cell / cols; }
static inline int cell_col(int cell) { return cell % cols; }
static inline u64 *cell_mask(int cell) { return wave + (size_t)cell * n_words; }

#define FOR_EACH_PATTERN(mask, p) \
    for (int w_ = 0; w_ < n_words; w_++) \
        for (u64 v_ = (mask)[w_]; v_ && (((p) = w_ * 64 + lowest_bit(v_)), 1); v_ &= v_ - 1)

void seed_random(u64 s);
double cpu_seconds(void);
double wall_seconds(void);
void load_model(const char *path);
void load_advisor(const char *path);
void recompute_cell(int cell);
void set_mask(int cell, const u64 *mask);
void set_single(int cell, int pattern);
void undo_to(int trail_mark);
int propagate(void);
int build_initial_wave(void);
void reset_wave(void);
int select_cell(void);
int count_decided(void);
void tile_position(int tr, int tc, int *cell, int *offset);
void tile_flags(int tr, int tc, int *can_empty, int *can_solid);
int tile_can_occupy(int tr, int tc);
char tile_char(int tr, int tc);
int check_state(int *furthest);
int check_grid(int *furthest);
int reach_smb(const unsigned char *empty, const unsigned char *solid, int w, int *furthest);
int reach_ki(const unsigned char *fall, const unsigned char *stand, const unsigned char *occupy, int w, int *furthest);
int flat_run_ok(int *first_failing);
int layout_of(int pattern);
int group_by_layout(int cell, u64 groups[][MAX_WORDS], int *used);
void window_features(int col);
void hidden_from_features(void);
double advisor_output(const float *hidden_layer);
double score_group(int cell, const u64 *group);
double score_current(int col);
void rollouts(int col, int *n_valid, int *n_pass);
int group_features(int cell, int pattern, unsigned char *out, int with_rollouts, int *n_valid, int *n_pass);
void sibling_records(int cell);
void encode_features(unsigned char *out);
void start_sampling(void);
void sample_decision(int cell, int pattern);
int choose(int cell, int mode);
int build(int mode, int data_mode);
int search_build(double time_cap, double t0);
int smc_batch(u64 master, double *ess, int *n_ok);
void smc_allocate(void);
void smc_restore_globals(void);
int smc_activate(int k);
void parse_options(int argc, char **argv);
int run_check_mode(int argc, char **argv);
void open_outputs(const char *prefix, int data_mode);
void write_stats(int n, long seed, int ok, int furthest, double dt, double dc);
void write_level(int n, int ok);
void write_samples(int n, int ok, int furthest);
void close_outputs(void);
#endif
