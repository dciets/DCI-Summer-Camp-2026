#include "receiver.h"
#include "solve.c"
#define ESPNOW_MAXDELAY 512

static const char *TAG = "esp32_receiver";

static QueueHandle_t espnow_event_queue = NULL;
static TaskHandle_t clk_in_task_handle = NULL;

static void espnow_cleanup();

static void IRAM_ATTR clk_in_isr_handler(void *arg)
{
    (void)arg;
    BaseType_t higher_priority_task_woken = pdFALSE;

    if (clk_in_task_handle != NULL)
    {
        vTaskNotifyGiveFromISR(clk_in_task_handle, &higher_priority_task_woken);
        if (higher_priority_task_woken == pdTRUE)
        {
            portYIELD_FROM_ISR();
        }
    }
}

static void process_clk_in_rising_edge(uint32_t edge_count)
{
    // ESP_LOGI(TAG, "CLK_IN rising edge #%" PRIu32, edge_count);
    next_tick();
}

static void clk_in_task(void *arg)
{
    (void)arg;
    uint32_t edge_count = 0;

    while (1)
    {
        ulTaskNotifyTake(pdFALSE, portMAX_DELAY);
        edge_count++;
        process_clk_in_rising_edge(edge_count);
    }
}

static void init_gpio()
{
    gpio_reset_pin(CLK_IN_PIN);
    gpio_set_direction(CLK_IN_PIN, GPIO_MODE_INPUT);
    gpio_set_pull_mode(CLK_IN_PIN, GPIO_PULLUP_ENABLE);
    ESP_ERROR_CHECK(gpio_set_intr_type(CLK_IN_PIN, GPIO_INTR_POSEDGE));

    gpio_reset_pin(WRITE_ENABLE_PIN);
    gpio_set_direction(WRITE_ENABLE_PIN, GPIO_MODE_OUTPUT);
    gpio_set_level(WRITE_ENABLE_PIN, 0);

    gpio_reset_pin(CMD_ENABLE_PIN_1);
    gpio_set_direction(CMD_ENABLE_PIN_1, GPIO_MODE_OUTPUT);
    gpio_set_level(CMD_ENABLE_PIN_1, 0);
    gpio_reset_pin(CMD_ENABLE_PIN_2);
    gpio_set_direction(CMD_ENABLE_PIN_2, GPIO_MODE_OUTPUT);
    gpio_set_level(CMD_ENABLE_PIN_2, 0);

    for (int i = 0; i < sizeof(INPUT_PINS) / sizeof(INPUT_PINS[0]); i++)
    {
        gpio_reset_pin(INPUT_PINS[i]);
        gpio_set_direction(INPUT_PINS[i], GPIO_MODE_OUTPUT);
        gpio_set_level(INPUT_PINS[i], 0);
    }
}

static esp_err_t clk_in_init(void)
{
    init_gpio();

    esp_err_t ret = gpio_install_isr_service(ESP_INTR_FLAG_IRAM);
    if (ret != ESP_OK && ret != ESP_ERR_INVALID_STATE)
    {
        return ret;
    }

    if (xTaskCreate(clk_in_task, "clk_in", 2048, NULL, 5, &clk_in_task_handle) != pdPASS)
    {
        return ESP_ERR_NO_MEM;
    }

    ESP_ERROR_CHECK(gpio_isr_handler_add(CLK_IN_PIN, clk_in_isr_handler, NULL));

    return ESP_OK;
}

static void print_device_mac_addr()
{
    uint8_t mac_addr[ESP_NOW_ETH_ALEN] = {0};
    esp_wifi_get_mac(ESPNOW_WIFI_IF, mac_addr);
    ESP_LOGI(TAG, "Device MAC Address: " MACSTR, MAC2STR(mac_addr));
}

static void process_recv_data(uint8_t *data, int data_len)
{
    if (crypto_data_initial_index == 105)
    {
        printf("FULL KEY: [");
        for (int i = 0; i < 105; i++)
        {
            printf("%02x", crypto_data[i]);
        }
        printf("]\n");
        printf("Decryption key: [");
        for (int i = crypto_data_index; i < 32 + crypto_data_index; i++)
        {
            printf("%02x", crypto_data[i]);
        }
        printf("]\n");
        printf("[DECRYPTED] Received data: ");
        for (int i = 0; i < data_len; i++)
        {
            if (program_state.current_command_index >= 20)
            {
                printf("%c ", data[i] ^ crypto_data[crypto_data_index] ^ key[i % 16] ^ flag_key[i % 32]);
            }
            else if (program_state.current_command_index >= 16)
            {
                printf("%02x ", data[i] ^ crypto_data[crypto_data_index] ^ key[i % 16]);
            }
            else
            {
                printf("%02x ", data[i] ^ crypto_data[crypto_data_index]);
            }
            crypto_data_index = (crypto_data_index + 1) % 105;
        }
        printf("\n");
    }
    else
    {
        printf("Received data: ");
        for (int i = 0; i < data_len; i++)
        {
            printf("%02x ", data[i]);
        }
        printf("\n");
    }
    if (program_state.finished_commands < 3)
    {
        printf("Not enough commands finished, ignoring received data\n");
        return;
    }

    if (crypto_data_initial_index >= sizeof(crypto_data))
    {
        printf("Crypto data buffer is full\n");
        return;
    }
    printf("Copying received data to crypto_data buffer at index %zu\n", crypto_data_initial_index);
    size_t len_to_copy = 105 - crypto_data_initial_index < data_len ? 105 - crypto_data_initial_index : data_len;
    memcpy(crypto_data + crypto_data_initial_index, data, len_to_copy);
    crypto_data_initial_index += len_to_copy;
    crypto_data_index = 32 - len_to_copy;
}

static void wifi_init(void)
{
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));
    ESP_ERROR_CHECK(esp_wifi_set_mode(ESPNOW_WIFI_MODE));
    ESP_ERROR_CHECK(esp_wifi_start());
    ESP_ERROR_CHECK(esp_wifi_set_channel(CONFIG_ESPNOW_CHANNEL, WIFI_SECOND_CHAN_NONE));
}

static void espnow_recv_cb(const esp_now_recv_info_t *recv_info, const uint8_t *data, int len)
{
    printf("Receive unicast ESPNOW data\n");
    espnow_event_recv_cb_t *recv_cb = malloc(sizeof(espnow_event_recv_cb_t));
    uint8_t *mac_addr = recv_info->src_addr;

    if (mac_addr == NULL || data == NULL || len <= 0)
    {
        ESP_LOGE(TAG, "Receive cb arg error");
        return;
    }

    ESP_LOGD(TAG, "Receive unicast ESPNOW data");

    memcpy(recv_cb->mac_addr, mac_addr, ESP_NOW_ETH_ALEN);
    recv_cb->data = malloc(len);
    if (recv_cb->data == NULL)
    {
        ESP_LOGE(TAG, "Malloc receive data fail");
        return;
    }
    memcpy(recv_cb->data, data, len);
    recv_cb->data_len = len;
    if (xQueueSend(espnow_event_queue, &recv_cb, ESPNOW_MAXDELAY) != pdTRUE)
    {
        ESP_LOGW(TAG, "Send receive queue fail");
        free(recv_cb->data);
    }
}

static void receive_espnow_task(void *)
{
    ESP_LOGI(TAG, "Start receiving data");

    espnow_event_recv_cb_t *recv_cb = NULL;

    print_device_mac_addr();
    while (xQueueReceive(espnow_event_queue, &recv_cb, portMAX_DELAY) == pdTRUE)
    {
        process_recv_data(recv_cb->data, recv_cb->data_len);
        free(recv_cb->data);
        free(recv_cb);
    }
    espnow_cleanup();
}

static esp_err_t espnow_init(void)
{
    espnow_event_queue = xQueueCreate(ESPNOW_QUEUE_SIZE, sizeof(espnow_event_recv_cb_t *));
    if (espnow_event_queue == NULL)
    {
        ESP_LOGE(TAG, "Create queue fail");
        return ESP_FAIL;
    }

    ESP_ERROR_CHECK(esp_now_init());
    ESP_ERROR_CHECK(esp_now_register_recv_cb(espnow_recv_cb));
    ESP_ERROR_CHECK(esp_now_set_pmk((uint8_t *)CONFIG_ESPNOW_PMK));
    xTaskCreate(receive_espnow_task, "receive", 2048, NULL, 4, NULL);
    return ESP_OK;
}

static void espnow_cleanup()
{
    vQueueDelete(espnow_event_queue);
    espnow_event_queue = NULL;
    esp_now_deinit();
}

void app_main(void)
{
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND)
    {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    wifi_init();
    espnow_init();
    init_program_state();
    ESP_ERROR_CHECK(clk_in_init());
    solve();
}
