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

typedef struct command_state_s
{
    command_t command;
    uint8_t input_byte_count;
    uint8_t current_input_index;
    uint8_t input_data[32];
    uint8_t current_step;
    state_t current_state;
} command_state_t;

typedef struct program_state_s
{
    command_state_t states[128];
    uint8_t last_command_index;
    uint8_t current_command_index;
    size_t finished_commands;
} program_state_t;

static const state_t commands_state_machine[5][40] = {
    [CMD_NOP] = {START_COMMAND, ENTERING_COMMAND, WAIT, WAIT, WAIT, WAIT, EXECUTE, EXECUTING, FINISHED},
    [CMD_MOVE_DATA] = {START_COMMAND, ENTERING_COMMAND, WAIT, WAIT, SENDING_BYTE, SENDING_BYTE, WAIT, WAIT, SENDING_BYTE, SENDING_BYTE, WAIT, WAIT, SENDING_BYTE, SENDING_BYTE, WAIT, WAIT, WAIT, WAIT, WAIT, EXECUTE, EXECUTING, FINISHED},
    [CMD_PROTECTED_READ_DATA] = {START_COMMAND, ENTERING_COMMAND, WAIT, WAIT, SENDING_BYTE, SENDING_BYTE, WAIT, WAIT, SENDING_BYTE, SENDING_BYTE, WAIT, WAIT, WAIT, WAIT, WAIT, EXECUTE, EXECUTING, FINISHED},
    [CMD_WRITE_DATA] = {START_COMMAND, ENTERING_COMMAND, WAIT, WAIT, SENDING_BYTE, SENDING_BYTE, WAIT, WAIT, SENDING_BYTE, SENDING_BYTE, SENDING_BYTE, SENDING_BYTE, SENDING_BYTE, SENDING_BYTE, SENDING_BYTE, SENDING_BYTE, WAIT, SENDING_BYTE, SENDING_BYTE, SENDING_BYTE, SENDING_BYTE, SENDING_BYTE, SENDING_BYTE, SENDING_BYTE, SENDING_BYTE, WAIT, WAIT, WAIT, WAIT, WAIT, WAIT, EXECUTE, EXECUTING, FINISHED}};

static uint8_t get_command_state_length(command_t command)
{
    const state_t *states = commands_state_machine[command];
    uint8_t length = 0;
    while (states[length] != FINISHED || length == 0)
    {
        length++;
    }
    return length;
}
extern program_state_t program_state;

void init_program_state();
void tick();
void setup_next_tick();
void next_tick();
void add_move_data_command_to_queue(uint16_t from_addr, uint16_t to_addr, uint16_t length);
void add_protected_read_command_to_queue(uint16_t key_addr, uint16_t to_addr);
void add_nop_command_to_queue();
void add_write_data_command_to_queue(uint8_t data[16], uint16_t to_addr);
#endif