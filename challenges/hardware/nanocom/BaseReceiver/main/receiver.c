#include "driver/gpio.h"

#define WRITE_ENABLE_PIN GPIO_NUM_19

#define CMD_ENABLE_PIN_1 GPIO_NUM_18
#define CMD_ENABLE_PIN_2 GPIO_NUM_5

#define INPUT_PIN_1 GPIO_NUM_32
#define INPUT_PIN_2 GPIO_NUM_33
#define INPUT_PIN_3 GPIO_NUM_25
#define INPUT_PIN_4 GPIO_NUM_26
#define INPUT_PIN_5 GPIO_NUM_27
#define INPUT_PIN_6 GPIO_NUM_14
#define INPUT_PIN_7 GPIO_NUM_12
#define INPUT_PIN_8 GPIO_NUM_13
static const gpio_num_t INPUT_PINS[] = {INPUT_PIN_1, INPUT_PIN_2, INPUT_PIN_3, INPUT_PIN_4, INPUT_PIN_5, INPUT_PIN_6, INPUT_PIN_7, INPUT_PIN_8};

static void init_gpio()
{
    gpio_reset_pin(WRITE_ENABLE_PIN);
    gpio_set_direction(WRITE_ENABLE_PIN, GPIO_MODE_OUTPUT);
    gpio_set_level(WRITE_ENABLE_PIN, 1);

    gpio_reset_pin(CMD_ENABLE_PIN_1);
    gpio_set_direction(CMD_ENABLE_PIN_1, GPIO_MODE_OUTPUT);
    gpio_set_level(CMD_ENABLE_PIN_1, 1);
    gpio_reset_pin(CMD_ENABLE_PIN_2);
    gpio_set_direction(CMD_ENABLE_PIN_2, GPIO_MODE_OUTPUT);
    gpio_set_level(CMD_ENABLE_PIN_2, 1);

    for (int i = 0; i < sizeof(INPUT_PINS) / sizeof(INPUT_PINS[0]); i++)
    {
        gpio_reset_pin(INPUT_PINS[i]);
        gpio_set_direction(INPUT_PINS[i], GPIO_MODE_OUTPUT);
        gpio_set_level(INPUT_PINS[i], 1);
    }
}

void app_main(void)
{
    init_gpio();
}
