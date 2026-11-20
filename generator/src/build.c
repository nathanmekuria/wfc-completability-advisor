#include "wfc.h"

int build(int mode, int data_mode) {
    reset_wave();
    start_sampling();
    while (1) {
        int cell = select_cell();
        if (cell < 0) return 1;
        int pattern = choose(cell, mode);
        n_decisions++;
        if (data_mode) sample_decision(cell, pattern);
        set_single(cell, pattern);
        if (!propagate()) return 0;
        trail_len = 0;
    }
}
