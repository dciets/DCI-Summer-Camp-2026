#ifndef __SC_GAMETIMER_H
#define __SC_GAMETIMER_H
#include <stdint.h>
#include <libdragon.h>

// Game timer definitions
// Ticks every 30th of a second
#define TICKS_PER_MS (TICKS_PER_SECOND / 1000)
#define GAMETICKS_PER_SECOND 30

void gametimer_init(void);
uint64_t gametimer_get_ticks(void);
bool gametimer_update(void);

static inline uint64_t get_total_ms(void)
{
    return (timer_ticks() / TICKS_PER_MS);
}

#endif
