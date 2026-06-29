#include "gametimer.h"

uint64_t _last_update_time;
uint64_t game_ticks;

void gametimer_init(void)
{
    _last_update_time = timer_ticks();
    game_ticks = 0;
}

uint64_t gametimer_get_ticks(void)
{
    return game_ticks;
}

bool gametimer_update(void)
{
    bool gametick_update = false;
    uint64_t current_time = timer_ticks();
    const uint64_t ticks_per_gametick = TICKS_PER_SECOND / GAMETICKS_PER_SECOND;
    uint64_t elapsed = current_time - _last_update_time;

    if (elapsed >= ticks_per_gametick)
    {
        uint64_t tick_count = elapsed / ticks_per_gametick;
        game_ticks += tick_count;
        _last_update_time += tick_count * ticks_per_gametick;
        gametick_update = true;
    }
    return gametick_update;
}
