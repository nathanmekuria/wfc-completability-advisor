#include "wfc.h"

static char line[1 << 16], rows[TILE_ROWS][1 << 13];

static int read_rows(FILE *in) {
    for (int r = 0; r < TILE_ROWS; r++) {
        if (!fgets(rows[r], sizeof rows[r], in)) return 0;
        rows[r][strcspn(rows[r], "\n")] = 0;
    }
    return 1;
}

static void fill_grids(void) {
    width = strlen(rows[0]);
    grid_empty = realloc(grid_empty, TILE_ROWS * width);
    grid_solid = realloc(grid_solid, TILE_ROWS * width);
    grid_occupy = realloc(grid_occupy, TILE_ROWS * width);
    for (int r = 0; r < TILE_ROWS; r++)
        for (int c = 0; c < width; c++) {
            unsigned char tile = rows[r][c];
            grid_solid[r * width + c] = is_solid[tile];
            grid_empty[r * width + c] = !is_solid[tile];
            grid_occupy[r * width + c] = is_occupiable[tile];
        }
}

int run_check_mode(int argc, char **argv) {
    parse_options(argc, argv);
    FILE *in = fopen(argv[3], "r");
    if (!in) { perror(argv[3]); return 1; }
    char path[1024];
    snprintf(path, sizeof path, "%s.jsonl", argv[6]);
    FILE *out = fopen(path, "w");
    int id, flag;
    while (fgets(line, sizeof line, in)) {
        if (line[0] != '#' || sscanf(line + 1, "%d %d", &id, &flag) != 2 || flag < 0) continue;
        if (!read_rows(in)) return 1;
        fill_grids();
        int furthest, ok = check_grid(&furthest);
        fprintf(out, "{\"i\":%d,\"flag\":%d,\"ok\":%d,\"maxx\":%d,\"w\":%d}\n", id, flag, ok, furthest, width);
    }
    fclose(out);
    fclose(in);
    return 0;
}
