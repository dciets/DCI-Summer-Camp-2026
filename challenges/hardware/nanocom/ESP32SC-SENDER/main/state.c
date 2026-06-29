#include "state.h"

const char *STATE_TAG = "esp32_state";

void activate_led_error(uint8_t error_code)
{
    if (error_code > MAX_VALUE(ERR_LED_PINS))
    {
        error_code = MAX_VALUE(ERR_LED_PINS);
    }
    for (int i = 0; i < LEN(ERR_LED_PINS); i++)
    {
        gpio_set_level(ERR_LED_PINS[i], (error_code >> i) & 1);
    }
}

void clear_led_error(void)
{
    for (int i = 0; i < LEN(ERR_LED_PINS); i++)
    {
        gpio_set_level(ERR_LED_PINS[i], 0);
    }
}

void fill_out_register_random(void)
{
    esp_fill_random(OUT_REGISTER, OUTPUT_REGISTER_SIZE);
}

static void reset_command_state(void)
{
    STATE.write_enable = false;
    STATE.current_state = IDLE;
    STATE.current_command = (command_info_t){0};
    STATE.current_param_index = 0;
    STATE.currently_used_small_registers = 0;
    STATE.currently_used_regular_registers = 0;
    STATE.input_register_size = SINGLE_BYTE;
    STATE.current_input_register_index = 0;
    STATE.read_cmd_mode_active = false;
    STATE.current_execution_step = START;
    STATE.idle_output_fill_active = false;
    STATE.hold_out_register_until_next_send = false;
    STATE.command_completed_in_previous_send_cycle = false;
    STATE.randomize_out_register_at_next_send = false;
    STATE.idle_output_fill_armed = false;
    memset(REGISTER_IN, 0, INPUT_REGISTER_SIZE);
}

static void latch_error(error_code_t error_code)
{
    STATE.current_error_code = error_code;
    STATE.error_recovery_state = ERROR_RECOVERY_WAIT_FOR_NEXT_SEND;
    activate_led_error(error_code);
    reset_command_state();
}

void read_state_pins()
{
    STATE.write_enable = gpio_get_level(WRITE_ENABLE_PIN) == 1;
    STATE.read_cmd_mode_active = gpio_get_level(CMD_ENABLE_PIN_1) == 1 && gpio_get_level(CMD_ENABLE_PIN_2) == 1;
}

void update_input_register()
{
    if (STATE.current_input_register_index >= REGISTER_SIZE(STATE.input_register_size) || STATE.input_register_size == SINGLE_BYTE)
    {
        STATE.current_input_register_index = 0;
        memset(REGISTER_IN, 0, REGISTER_SIZE(STATE.input_register_size));
    }
    uint8_t bit_value = 0;
    for (int i = 0; i < LEN(INPUT_PINS); i++)
    {
        bit_value <<= 1;
        bit_value |= gpio_get_level(INPUT_PINS[i]) & 1;
    }
    REGISTER_IN[STATE.current_input_register_index] = bit_value;
    if (STATE.input_register_size != SINGLE_BYTE)
    {
        STATE.current_input_register_index++;
    }
}

void set_input_register_size()
{
    if (STATE.current_command.param_count == 0)
    {
        STATE.input_register_size = SINGLE_BYTE;
        return;
    }
    switch (STATE.current_command.params[STATE.current_param_index])
    {
    case SMALL_REGISTER:
        STATE.input_register_size = TWO_BYTES;
        break;
    case REGULAR_REGISTER:
        STATE.input_register_size = EIGHT_BYTES;
        break;
    }
}

uint8_t *next_register()
{
    uint8_t *current_register = NULL;
    switch (STATE.current_command.params[STATE.current_param_index])
    {
    case SMALL_REGISTER:
        if (STATE.currently_used_small_registers >= LEN(SMALL_INTERNAL_REGISTERS))
        {
            return NULL;
        }
        current_register = SMALL_INTERNAL_REGISTERS[STATE.currently_used_small_registers];
        STATE.currently_used_small_registers++;
        break;
    case REGULAR_REGISTER:
        if (STATE.currently_used_regular_registers >= LEN(REGULAR_INTERNAL_REGISTERS))
        {
            return NULL;
        }
        current_register = REGULAR_INTERNAL_REGISTERS[STATE.currently_used_regular_registers];
        STATE.currently_used_regular_registers++;
        break;
    default:
        break;
    }
    return current_register;
}

void reset_state()
{
    reset_command_state();
    STATE.current_error_code = 0;
    STATE.error_recovery_state = ERROR_RECOVERY_NONE;
    STATE.idle_output_fill_armed = false;
    STATE.hold_out_register_until_next_send = false;
    clear_led_error();
}

void on_espnow_send_boundary(void)
{
    switch (STATE.error_recovery_state)
    {
    case ERROR_RECOVERY_WAIT_FOR_NEXT_SEND:
        STATE.error_recovery_state = ERROR_RECOVERY_WAIT_FOR_RESET_SEND;
        break;
    case ERROR_RECOVERY_WAIT_FOR_RESET_SEND:
        STATE.current_error_code = 0;
        STATE.error_recovery_state = ERROR_RECOVERY_NONE;
        clear_led_error();
        break;
    case ERROR_RECOVERY_NONE:
    default:
        break;
    }

    // Preserve a completed command's output for two sends, then randomize before the third.
    if (STATE.hold_out_register_until_next_send)
    {
        STATE.hold_out_register_until_next_send = false;
        STATE.command_completed_in_previous_send_cycle = true;
        STATE.idle_output_fill_armed = false;
        STATE.idle_output_fill_active = false;
        return;
    }

    if (STATE.command_completed_in_previous_send_cycle)
    {
        STATE.command_completed_in_previous_send_cycle = false;
        STATE.randomize_out_register_at_next_send = true;
        STATE.idle_output_fill_armed = false;
        STATE.idle_output_fill_active = false;
        return;
    }

    if (STATE.randomize_out_register_at_next_send)
    {
        fill_out_register_random();
        STATE.randomize_out_register_at_next_send = false;
        STATE.idle_output_fill_armed = false;
        STATE.idle_output_fill_active = true;
        return;
    }

    STATE.idle_output_fill_armed = true;
}
result_t handle_command_execution()
{
    switch (STATE.current_execution_step)
    {
    case START:
        uint8_t command_type = REGISTER_IN[0];
        if (command_type >= COMMAND_TYPE_COUNT)
        {
            STATE.current_state = IDLE;
            return (result_t){.success = false, .error_code = INVALID_COMMAND};
        }
        command_type_t cmd_type = (command_type_t)command_type;
        STATE.current_command = get_command_info(cmd_type);

        STATE.current_execution_step = NEXT_EXECUTION_STEP;
        STATE.currently_used_regular_registers = 0;
        STATE.currently_used_small_registers = 0;
        STATE.current_input_register_index = 0;
        set_input_register_size();
        memset(REGISTER_IN, 0, INPUT_REGISTER_SIZE);
        break;
    case READING_PARAM_LOW_STEP:
        uint8_t *current_register = next_register();
        if (current_register == NULL || STATE.currently_used_small_registers > LEN(SMALL_INTERNAL_REGISTERS) || STATE.currently_used_regular_registers > LEN(REGULAR_INTERNAL_REGISTERS))
        {
            STATE.current_state = IDLE;
            return (result_t){.success = false, .error_code = INVALID_PARAMETER};
        }
        register_type_t current_param_type = STATE.current_command.params[STATE.current_param_index];

        memcpy(current_register, REGISTER_IN, REGISTER_SIZE(STATE.input_register_size));

        if (current_param_type == REGULAR_REGISTER)
        {
            STATE.current_execution_step = READING_PARAM_HIGH_STEP;
            STATE.current_state = READING_INPUT_PINS;
        }
        else
        {
            STATE.current_execution_step = NEXT_EXECUTION_STEP;
            STATE.current_param_index++;
        }
        STATE.current_input_register_index = 0;
        memset(REGISTER_IN, 0, INPUT_REGISTER_SIZE);
        break;
    case READING_PARAM_HIGH_STEP:
        current_register = REGULAR_INTERNAL_REGISTERS[STATE.currently_used_regular_registers - 1];
        memcpy(current_register + INPUT_REGISTER_SIZE, REGISTER_IN, INPUT_REGISTER_SIZE);
        STATE.current_execution_step = NEXT_EXECUTION_STEP;
        STATE.current_param_index++;
        STATE.current_input_register_index = 0;
        memset(REGISTER_IN, 0, INPUT_REGISTER_SIZE);
        break;
    case NEXT_EXECUTION_STEP:
        uint8_t param_len = STATE.current_command.param_count;
        if (STATE.current_param_index < param_len)
        {
            STATE.current_execution_step = READING_PARAM_LOW_STEP;
            STATE.current_input_register_index = 0;
            set_input_register_size();
            memset(REGISTER_IN, 0, INPUT_REGISTER_SIZE);
            STATE.current_state = READING_INPUT_PINS;
            return (result_t){.success = true, .error_code = 0};
        }
        if (STATE.read_cmd_mode_active)
        {
            STATE.current_execution_step = WAITING_FOR_EXECUTION;
            STATE.current_state = EXECUTING_COMMAND;
            return (result_t){.success = true, .error_code = 0};
        }
        STATE.current_execution_step = EXECUTE;
        break;
    case WAITING_FOR_EXECUTION:
        if (STATE.read_cmd_mode_active == false)
        {
            STATE.current_execution_step = EXECUTE;
            return (result_t){.success = true, .error_code = 0};
        }
        break;
    case EXECUTE:
        if (STATE.read_cmd_mode_active)
        {
            return (result_t){.success = false, .error_code = ATTEMPT_TO_EXECUTE_COMMAND_WHEN_READING};
        }

        result_t res = execute_current_command();
        reset_state();
        if (!res.success)
        {
            STATE.current_error_code = res.error_code;
            return res;
        }
        STATE.hold_out_register_until_next_send = true;
        STATE.idle_output_fill_armed = false;
        STATE.idle_output_fill_active = false;
        break;
    default:
        break;
    }
    return (result_t){.success = true, .error_code = 0};
}
void tick()
{
    read_state_pins();
    if (STATE.error_recovery_state != ERROR_RECOVERY_NONE)
    {
        STATE.current_state = IDLE;
        STATE.idle_output_fill_active = false;
        return;
    }
    if (STATE.idle_output_fill_armed || STATE.idle_output_fill_active)
    {
        fill_out_register_random();
        STATE.idle_output_fill_armed = false;
        STATE.idle_output_fill_active = true;
    }
    switch (STATE.current_state)
    {
    case IDLE:
        if (STATE.read_cmd_mode_active)
        {
            STATE.current_state = READING_INPUT_PINS;
        }
        break;
    case READING_INPUT_PINS:
        if (!STATE.read_cmd_mode_active)
        {
            latch_error(INTERUPTED_COMMAND);
            break;
        }
        update_input_register();
        if (STATE.input_register_size == SINGLE_BYTE || STATE.current_input_register_index == REGISTER_SIZE(STATE.input_register_size))
        {
            STATE.current_state = EXECUTING_COMMAND;
        }
        break;
    case EXECUTING_COMMAND:

        result_t res = handle_command_execution();
        if (!res.success)
        {
            ESP_LOGE(STATE_TAG, "Error executing command, error code: %d", res.error_code);
            latch_error(res.error_code);
        }

        break;
    default:
        break;
    }
}
