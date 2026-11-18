#include "wfc.h"

typedef struct {
    int trail_mark, cell;
    u64 remaining[MAX_WORDS];
} Frame;

static Frame *frames;
static int n_frames, frame_cap, since_check;

static int checked(void) {
    n_checks++;
    int ok = check_state(NULL);
    if (!ok) n_prunes++;
    return ok;
}

static int decide(int cell) {
    if (n_frames == frame_cap) {
        frame_cap = frame_cap ? frame_cap * 2 : 1024;
        frames = realloc(frames, sizeof(Frame) * frame_cap);
    }
    Frame *f = &frames[n_frames++];
    f->trail_mark = trail_len;
    f->cell = cell;
    memcpy(f->remaining, cell_mask(cell), 8 * n_words);
    int p = choose(cell, search_mode);
    n_decisions++;
    f->remaining[p / 64] &= ~(1ULL << (p % 64));
    set_single(cell, p);
    int ok = propagate();
    if (ok && ++since_check >= check_every) {
        since_check = 0;
        ok = checked();
    }
    return ok;
}

static int next_alternative(const Frame *f) {
    const double *weight = row_weight + cell_row(f->cell) * n_patterns;
    double total = 0, u;
    int p;
    FOR_EACH_PATTERN(f->remaining, p) total += weight[p];
    u = uniform() * total;
    FOR_EACH_PATTERN(f->remaining, p) {
        u -= weight[p];
        if (u <= 0) return p;
    }
    for (int w = n_words - 1; w >= 0; w--)
        if (f->remaining[w]) return w * 64 + 63 - __builtin_clzll(f->remaining[w]);
    return -1;
}

static int backtrack(long *n_back) {
    while (1) {
        if (n_frames == 0 || *n_back >= max_backtracks) return -1;
        Frame *f = &frames[n_frames - 1];
        undo_to(f->trail_mark);
        stack_len = 0;
        (*n_back)++;
        n_backtracks++;
        int any = 0;
        for (int w = 0; w < n_words; w++) any |= f->remaining[w] != 0;
        if (!any) { n_frames--; continue; }
        int p = next_alternative(f);
        f->remaining[p / 64] &= ~(1ULL << (p % 64));
        set_single(f->cell, p);
        int ok = propagate();
        if (ok) ok = checked();
        since_check = 0;
        if (ok) return 1;
    }
}

int search_build(double time_cap, double t0) {
    while (wall_seconds() - t0 < time_cap) {
        reset_wave();
        n_frames = 0;
        since_check = 0;
        long n_back = 0;
        while (1) {
            int cell = select_cell(), ok;
            if (cell < 0) {
                n_checks++;
                if (check_state(NULL)) return 1;
                ok = 0;
            } else {
                ok = decide(cell);
            }
            if (!ok && backtrack(&n_back) < 0) { n_restarts++; break; }
        }
    }
    return 0;
}
