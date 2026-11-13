#include "wfc.h"

void tile_position(int tr, int tc, int *cell, int *offset) {
    int pr = tr < PATTERN_ROWS ? tr : PATTERN_ROWS - 1, pc = tc < cols ? tc : cols - 1;
    *cell = pr * cols + pc;
    *offset = (tr < PATTERN_ROWS ? 0 : 2) + (tc < cols ? 0 : 1);
}

static int mask_overlaps(int tr, int tc, u64 masks[4][MAX_WORDS]) {
    int cell, offset;
    tile_position(tr, tc, &cell, &offset);
    const u64 *m = cell_mask(cell);
    for (int w = 0; w < n_words; w++)
        if (m[w] & masks[offset][w]) return 1;
    return 0;
}

void tile_flags(int tr, int tc, int *can_empty, int *can_solid) {
    *can_empty = mask_overlaps(tr, tc, can_empty_mask);
    *can_solid = mask_overlaps(tr, tc, can_solid_mask);
}

int tile_can_occupy(int tr, int tc) { return mask_overlaps(tr, tc, can_occupy_mask); }

char tile_char(int tr, int tc) {
    int cell, offset;
    tile_position(tr, tc, &cell, &offset);
    const u64 *m = cell_mask(cell);
    for (int w = 0; w < n_words; w++)
        if (m[w]) return pattern_tiles[w * 64 + lowest_bit(m[w])][offset];
    return '!';
}

int flat_run_ok(int *first_failing) {
    static unsigned char *gap;
    static int gap_cap;
    if (width > gap_cap) { gap = realloc(gap, width); gap_cap = width; }
    const unsigned char *bottom = grid_empty + (size_t)(TILE_ROWS - 1) * width;
    memset(gap, 0, width);
    for (int x = 0; x < width;) {
        if (!bottom[x]) { x++; continue; }
        int end = x;
        while (end < width && bottom[end]) end++;
        if (end - x >= 2) memset(gap + x, 1, end - x);
        x = end;
    }
    int run = 0;
    for (int x = 0; x < width; x++) {
        if (gap[x]) run = 0;
        else if (++run > max_flat_run) { *first_failing = x; return 0; }
    }
    return 1;
}

int check_grid(int *furthest) {
    int reached;
#ifdef GAME_KI
    int ok = reach_ki(grid_empty, grid_solid, grid_occupy, width, &reached);
#else
    int ok = reach_smb(grid_empty, grid_solid, width, &reached);
#endif
    int first_failing;
    if (max_flat_run > 0 && !flat_run_ok(&first_failing)) {
        ok = 0;
        if (first_failing - 1 < reached) reached = first_failing - 1;
    }
    if (furthest) *furthest = reached;
    return ok;
}

int check_state(int *furthest) {
    for (int tr = 0; tr < TILE_ROWS; tr++)
        for (int tc = 0; tc < width; tc++) {
            int e, s;
            tile_flags(tr, tc, &e, &s);
            grid_empty[tr * width + tc] = e;
            grid_solid[tr * width + tc] = s;
#ifdef GAME_KI
            grid_occupy[tr * width + tc] = tile_can_occupy(tr, tc);
#endif
        }
    return check_grid(furthest);
}
