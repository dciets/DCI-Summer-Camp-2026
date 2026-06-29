#include "command_state.h"

program_state_t program_state = {{{0}}, 0, 0, 0};

void add_write_data_command_to_queue(uint8_t data[16], uint16_t addr)
{
    command_state_t current_command = (command_state_t){CMD_WRITE_DATA, 0, 0, {0}, 0, START_COMMAND};
    for (size_t i = 0; i < 2; i++)
    {
        current_command.input_data[current_command.current_input_index] = (addr >> (8 * (1 - i))) & 0xFF;
        current_command.current_input_index++;
    }
    for (size_t i = 0; i < 16; i++)
    {
        current_command.input_data[current_command.current_input_index] = data[i];
        current_command.current_input_index++;
    }
    current_command.current_input_index = 0;
    program_state.states[program_state.last_command_index] = current_command;
    printf("Added WRITE_DATA command to queue with data: ");
    for (size_t i = 0; i < 16; i++)
    {
        printf("%02x ", data[i]);
    }
    printf("and address: %04x\n", addr);
    program_state.last_command_index++;
}

void add_move_data_command_to_queue(uint16_t from_addr, uint16_t to_addr, uint16_t length)
{
    command_state_t current_command = (command_state_t){CMD_MOVE_DATA, 0, 0, {0}, 0, START_COMMAND};
    for (size_t i = 0; i < 2; i++)
    {
        current_command.input_data[current_command.current_input_index] = (from_addr >> (8 * (1 - i))) & 0xFF;
        current_command.current_input_index++;
    }
    for (size_t i = 0; i < 2; i++)
    {
        current_command.input_data[current_command.current_input_index] = (to_addr >> (8 * (1 - i))) & 0xFF;
        current_command.current_input_index++;
    }
    for (size_t i = 0; i < 2; i++)
    {
        current_command.input_data[current_command.current_input_index] = (length >> (8 * (1 - i))) & 0xFF;
        current_command.current_input_index++;
    }
    current_command.current_input_index = 0;
    program_state.states[program_state.last_command_index] = current_command;
    program_state.last_command_index++;
}
void add_protected_read_command_to_queue(uint16_t key_addr, uint16_t to_addr)
{
    command_state_t current_command = (command_state_t){CMD_PROTECTED_READ_DATA, 0, 0, {0}, 0, START_COMMAND};
    for (size_t i = 0; i < 2; i++)
    {
        current_command.input_data[current_command.current_input_index] = (key_addr >> (8 * (1 - i))) & 0xFF;
        current_command.current_input_index++;
    }
    for (size_t i = 0; i < 2; i++)
    {
        current_command.input_data[current_command.current_input_index] = (to_addr >> (8 * (1 - i))) & 0xFF;
        current_command.current_input_index++;
    }
    current_command.current_input_index = 0;
    program_state.states[program_state.last_command_index] = current_command;
    program_state.last_command_index++;
}
void add_nop_command_to_queue()
{
    program_state.states[program_state.last_command_index] = (command_state_t){CMD_NOP, 0, 0, {0}, 0, START_COMMAND};
    program_state.last_command_index++;
}
command_t get_command_from_queue()
{
    if (program_state.current_command_index == 0)
    {
        return IDLE;
    }
    for (size_t i = 0; i < program_state.current_command_index; i++)
    {
        if (program_state.states[i].command != IDLE)
        {
            command_t cmd = program_state.states[i].command;
            program_state.states[i].command = IDLE;
            return cmd;
        }
    }
    return IDLE;
}

void tick()
{
    command_state_t *current_command_state = &program_state.states[program_state.current_command_index];
    if (current_command_state->command == IDLE)
    {
        set_cmd_enable_pins(false);
        set_write_enable_pin(false);
        set_input_pins_state(0);
        return;
    }

    state_t next_state = commands_state_machine[current_command_state->command][current_command_state->current_step];
    current_command_state->current_state = next_state;

    switch (next_state)
    {
    case START_COMMAND:
        set_cmd_enable_pins(true);
        set_write_enable_pin(false);
        set_input_pins_state(current_command_state->command);
        break;
    case ENTERING_COMMAND:
    case WAIT:
    case EXECUTING:
        break;
    case FINISHED:
        program_state.finished_commands++;
        break;
    case SENDING_BYTE:
        set_input_pins_state(current_command_state->input_data[current_command_state->current_input_index]);
        current_command_state->current_input_index++;
        break;
    case EXECUTE:
        printf("Executing command: %d\n", current_command_state->command);
        set_cmd_enable_pins(false);
        set_write_enable_pin(true);
        break;
    default:
        ESP_LOGE("CommandState", "Invalid state in state machine");
        return;
    }
}

void setup_next_tick()
{
    command_state_t *current_command_state = &program_state.states[program_state.current_command_index];
    if (current_command_state->command == IDLE)
    {
        return;
    }

    current_command_state->current_step++;
    if (current_command_state->current_step > get_command_state_length(current_command_state->command))
    {
        program_state.current_command_index++;
        return;
    }
}

void next_tick()
{
    tick();
    setup_next_tick();
}

void init_program_state()
{
    for (size_t i = 0; i < 32; i++)
    {
        program_state.states[i].command = IDLE;
    }
}
