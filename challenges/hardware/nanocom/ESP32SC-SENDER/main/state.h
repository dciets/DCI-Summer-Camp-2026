#ifndef STATE_H
#define STATE_H

#include <stdbool.h>
#include <stdint.h>

#include "driver/gpio.h"
#include "helper.h"
#include "esp_random.h"
#include "esp_log.h"
#include <stdlib.h>
#include "memory.h"
#include "commands.h"
#include "global_state.h"
#define WRITE_ENABLE_PIN GPIO_NUM_33

#define ERR_LED_PIN_1 GPIO_NUM_27
#define ERR_LED_PIN_2 GPIO_NUM_14
#define ERR_LED_PIN_3 GPIO_NUM_12
#define ERR_LED_PIN_4 GPIO_NUM_13

#define CMD_ENABLE_PIN_1 GPIO_NUM_35
#define CMD_ENABLE_PIN_2 GPIO_NUM_34

#define INPUT_PIN_1 GPIO_NUM_15
#define INPUT_PIN_2 GPIO_NUM_2
#define INPUT_PIN_3 GPIO_NUM_4
#define INPUT_PIN_4 GPIO_NUM_16
#define INPUT_PIN_5 GPIO_NUM_17
#define INPUT_PIN_6 GPIO_NUM_5
#define INPUT_PIN_7 GPIO_NUM_18
#define INPUT_PIN_8 GPIO_NUM_19

#define CLK_OUT_PIN GPIO_NUM_23

static const gpio_num_t ERR_LED_PINS[] = {ERR_LED_PIN_1, ERR_LED_PIN_2, ERR_LED_PIN_3, ERR_LED_PIN_4};
static const gpio_num_t INPUT_PINS[] = {INPUT_PIN_1, INPUT_PIN_2, INPUT_PIN_3, INPUT_PIN_4, INPUT_PIN_5, INPUT_PIN_6, INPUT_PIN_7, INPUT_PIN_8};
extern const char *STATE_TAG;
// CODES:
// 1: WRITE ATTEMPT IN READ-ONLY MEMORY
// 2: INVALID MEMORY ADDRESS
// 3: UNAUTHORIZED WRITE ATTEMPT
// 4: UNAUTHORIZED READ ATTEMPT
// 5: ATTEMPT TO WRITE OUT OF BOUNDS
// 6: ATTEMPT TO READ OUT OF BOUNDS
// 7: INVALID COMMAND
// 8: INVALID PARAMETER
// 9: INTERRUPTED COMMAND
// 10: ATTEMPT TO EXECUTE COMMAND WHEN READING
// 11: ATTEMPT TO OPERATE OUT OF BOUNDS
void activate_led_error(uint8_t error_code);
void clear_led_error(void);
void on_espnow_send_boundary(void);
void fill_out_register_random(void);
void tick();
#endif
