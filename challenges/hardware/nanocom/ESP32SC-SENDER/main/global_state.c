#include "global_state.h"

state_t STATE = {
    .write_enable = false,
    .current_state = IDLE,
    .current_command = {0},
    .current_param_index = 0,
    .currently_used_small_registers = 0,
    .currently_used_regular_registers = 0,
    .current_error_code = 0,
    .input_register_size = SINGLE_BYTE,
    .current_input_register_index = 0,
    .current_execution_step = START,
    .read_cmd_mode_active = false,
    .error_recovery_state = ERROR_RECOVERY_NONE,
    .idle_output_fill_armed = false,
    .idle_output_fill_active = false,
    .hold_out_register_until_next_send = false,
    .command_completed_in_previous_send_cycle = false,
    .randomize_out_register_at_next_send = false};
