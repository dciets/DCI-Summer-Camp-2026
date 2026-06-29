#include "clock.h"

const char *CLOCK_TAG = "esp32_clock";
static gptimer_handle_t clock_timer = NULL;
static int clock_cycle_count = 0;

bool IRAM_ATTR on_timer(gptimer_handle_t timer,
                        const gptimer_alarm_event_data_t *edata,
                        void *user_ctx)
{
    BaseType_t hp_task_woken = pdFALSE;
    vTaskNotifyGiveFromISR(my_task_handle, &hp_task_woken);
    return hp_task_woken == pdTRUE;
}

void on_falling_edge_detected()
{
    tick();
    if (clock_cycle_count % ESPNOW_SEND_CLOCK_CYCLE_DELAY == 0)
    {
        on_espnow_send_boundary();
        if (espnow_queue != NULL)
        {
            xQueueSend(espnow_queue, NULL, 0);
        }
    }
}

void falling_edge_task(void *pvParameter)
{
    while (xQueueReceive(falling_edge_queue, NULL, portMAX_DELAY) == pdTRUE)
    {
        on_falling_edge_detected();
    }
}

void run_clock_task(void *pvParameter)
{
    static bool toggle = true;
    while (1)
    {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

        gpio_set_level(CLK_OUT_PIN, toggle);
        if (!toggle && falling_edge_queue != NULL)
        {
            clock_cycle_count++;
            xQueueSend(falling_edge_queue, NULL, 0);
        }
        toggle = !toggle;
    }
}

void init_clock_timer(void)
{
    xTaskCreate(run_clock_task, "clock_task", 2048, NULL, 4, &my_task_handle);

    gptimer_config_t timer_config = {
        .clk_src = GPTIMER_CLK_SRC_DEFAULT,
        .direction = GPTIMER_COUNT_UP,
        .resolution_hz = 1000000, // 1 tick = 1 us
    };
    ESP_ERROR_CHECK(gptimer_new_timer(&timer_config, &clock_timer));

    gptimer_event_callbacks_t cbs = {
        .on_alarm = on_timer,

    };
    ESP_ERROR_CHECK(gptimer_register_event_callbacks(clock_timer, &cbs, NULL));

    gptimer_alarm_config_t alarm_config = {
        .alarm_count = CLOCK_TIMER_INTERVAL_MS * 1000, // 100 ms
        .reload_count = 0,
        .flags.auto_reload_on_alarm = true,
    };
    ESP_ERROR_CHECK(gptimer_set_alarm_action(clock_timer, &alarm_config));

    ESP_ERROR_CHECK(gptimer_enable(clock_timer));
    ESP_ERROR_CHECK(gptimer_start(clock_timer));
    xTaskCreate(falling_edge_task, "falling_edge_task", 2048, NULL, 4, NULL);
}
 