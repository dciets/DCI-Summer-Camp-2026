#ifndef COMMAND_STATE_H
#define COMMAND_STATE_H

#include <stdint.h>
#include <pins_state.h>
#include "esp_log.h"
typedef enum command_e
{

    CMD_NOP = 0,
    CMD_MOVE_DATA = 1,
    CMD_PROTECTED_READ_DATA = 2,
    CMD_WRITE_DATA = 3,
    IDLE = 4
} command_t;

typedef enum state_e
{
    START_COMMAND,
    ENTERING_COMMAND,
    WAIT,
    SENDING_BYTE,
    EXECUTE,
    EXECUTING,
    FINISHED
} state_t;

void tick();
void setup_next_tick();
void next_tick();

#endif