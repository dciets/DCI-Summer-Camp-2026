#include "command_state.h"


void next_tick()
{
    tick();
    setup_next_tick();
}
