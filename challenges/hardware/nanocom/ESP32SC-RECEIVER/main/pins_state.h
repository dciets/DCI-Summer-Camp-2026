#ifndef PINS_STATE_H
#define PINS_STATE_H
#include "driver/gpio.h"


#define CLK_IN_PIN GPIO_NUM_4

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

void set_input_pins_state(uint8_t state);
void set_cmd_enable_pins(bool enable);
void set_write_enable_pin(bool enable);

#endif