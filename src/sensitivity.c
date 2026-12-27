#include <zephyr/sys/atomic.h>

#include "sensitivity.h"

// At 800 CPI these ratios give 400, 600, 720, 900 and 1200 effective CPI.
static const uint8_t pointer_ratios[] = {20, 30, 36, 45, 60};
static atomic_t levels[ROBA_SENSITIVITY_MODE_COUNT] = {ATOMIC_INIT(2), ATOMIC_INIT(2)};

uint8_t roba_sensitivity_numerator(enum roba_sensitivity_mode mode) {
    uint8_t level = (uint8_t)atomic_get(&levels[mode]);
    return mode == ROBA_SENSITIVITY_POINTER ? pointer_ratios[level] : (level + 2) * 10;
}

void roba_sensitivity_adjust(enum roba_sensitivity_mode mode, bool increase) {
    atomic_val_t previous;
    atomic_val_t next;

    do {
        previous = atomic_get(&levels[mode]);
        next = previous + (increase ? 1 : -1);
        if (next < 0 || next > 4) {
            return;
        }
    } while (!atomic_cas(&levels[mode], previous, next));
}
