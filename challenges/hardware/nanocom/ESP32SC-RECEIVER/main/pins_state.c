#include "pins_state.h"

void set_input_pins_state(uint8_t state)
{
    for (size_t i = 0; i < 8; i++)
    {
        gpio_set_level(INPUT_PINS[8 - i - 1], (state >> i) & 0x01);
    }
}

void set_cmd_enable_pins(bool enable)
{
    gpio_set_level(CMD_ENABLE_PIN_1, enable ? 1 : 0);
    gpio_set_level(CMD_ENABLE_PIN_2, enable ? 1 : 0);
}

void set_write_enable_pin(bool enable)
{
    gpio_set_level(WRITE_ENABLE_PIN, enable ? 1 : 0);
}