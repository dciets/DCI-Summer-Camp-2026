#ifndef CLOCK_H
#define CLOCK_H

#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "driver/gptimer.h"
#include "driver/gpio.h"
#include "core.h"
#include "esp_log.h"
#include "state.h"

#define CLOCK_TIMER_INTERVAL_MS 50

#define ESPNOW_SEND_CLOCK_CYCLE_DELAY 32

extern TaskHandle_t my_task_handle;
extern QueueHandle_t falling_edge_queue;
extern const char *CLOCK_TAG;

bool on_timer(gptimer_handle_t timer,
              const gptimer_alarm_event_data_t *edata,
              void *user_ctx);
void on_falling_edge_detected(void);
void falling_edge_task(void *pvParameter);
void run_clock_task(void *pvParameter);
void init_clock_timer(void);
#endif
