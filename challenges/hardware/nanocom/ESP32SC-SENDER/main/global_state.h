#ifndef GLOBAL_STATE_H
#define GLOBAL_STATE_H
#include <stdbool.h>
#include <stdint.h>
#include "helper.h"
typedef enum states_e
{
    IDLE,
    READING_INPUT_PINS,
    EXECUTING_COMMAND
} state_machine_t;

typedef enum cmd_execution_state_e
{
    START,
    READING_PARAM_HIGH_STEP,
    READING_PARAM_LOW_STEP,
    NEXT_EXECUTION_STEP,
    WAITING_FOR_EXECUTION,
    EXECUTE,
} cmd_execution_state_t;

typedef enum command_type_e
{
    NOP,
    // From_Addr, To_Addr, Length
    MOVE_DATA,
    // Key_Addr, To_Addr
    PROTECTED_READ_DATA,
    // To_Addr, Data (We expect the data to be in REGISTER_F)
    WRITE_DATA,
    COMMAND_TYPE_COUNT
} command_type_t;

typedef enum input_register_size_e
{
    SINGLE_BYTE,
    TWO_BYTES,
    EIGHT_BYTES
} input_register_mode_t;

typedef enum error_recovery_state_e
{
    ERROR_RECOVERY_NONE,
    ERROR_RECOVERY_WAIT_FOR_NEXT_SEND,
    ERROR_RECOVERY_WAIT_FOR_RESET_SEND,
} error_recovery_state_t;

typedef enum register_type_e
{
    SMALL_REGISTER,
    REGULAR_REGISTER
} register_type_t;

typedef struct command_info_s
{
    command_type_t type;
    uint8_t param_count;
    register_type_t *params;
    result_t (*execute)(void);
} command_info_t;

typedef struct state_s
{
    bool write_enable;
    state_machine_t current_state;
    command_info_t current_command;
    uint8_t current_param_index;
    uint8_t currently_used_small_registers;
    uint8_t currently_used_regular_registers;
    error_code_t current_error_code;
    input_register_mode_t input_register_size;
    uint8_t current_input_register_index;
    bool read_cmd_mode_active;
    cmd_execution_state_t current_execution_step;
    error_recovery_state_t error_recovery_state;
    bool idle_output_fill_armed;
    bool idle_output_fill_active;
    bool hold_out_register_until_next_send;
    bool command_completed_in_previous_send_cycle;
    bool randomize_out_register_at_next_send;
} state_t;

extern state_t STATE;

#define REGISTER_SIZE(register_mode) (register_mode == SINGLE_BYTE ? 1 : (register_mode == TWO_BYTES ? 2 : 8))

#endif // GLOBAL_STATE_H
