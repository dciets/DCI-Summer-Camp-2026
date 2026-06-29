
#include "sender_main.h"
TaskHandle_t my_task_handle = NULL;

#define ESPNOW_MAXDELAY 512

const char *TAG = "esp32_sender";
static const uint8_t BROADCAST_MAC[ESP_NOW_ETH_ALEN] = {0xb0, 0xcb, 0xd8, 0xce, 0xba, 0x29};

static char send_buffer[32] = {0};

static void espnow_cleanup(espnow_send_param_t *send_param);

static void gpio_init(void)
{
    gpio_reset_pin(CLK_OUT_PIN);
    gpio_set_direction(CLK_OUT_PIN, GPIO_MODE_OUTPUT);
    gpio_set_level(CLK_OUT_PIN, 0);

    gpio_reset_pin(WRITE_ENABLE_PIN);
    gpio_set_direction(WRITE_ENABLE_PIN, GPIO_MODE_INPUT);

    for (int i = 0; i < sizeof(ERR_LED_PINS) / sizeof(ERR_LED_PINS[0]); i++)
    {
        gpio_reset_pin(ERR_LED_PINS[i]);
        gpio_set_direction(ERR_LED_PINS[i], GPIO_MODE_OUTPUT);
        gpio_set_level(ERR_LED_PINS[i], 0);
    }

    gpio_reset_pin(CMD_ENABLE_PIN_1);
    gpio_set_direction(CMD_ENABLE_PIN_1, GPIO_MODE_INPUT);
    gpio_reset_pin(CMD_ENABLE_PIN_2);
    gpio_set_direction(CMD_ENABLE_PIN_2, GPIO_MODE_INPUT);

    for (int i = 0; i < sizeof(INPUT_PINS) / sizeof(INPUT_PINS[0]); i++)
    {
        gpio_reset_pin(INPUT_PINS[i]);
        gpio_set_direction(INPUT_PINS[i], GPIO_MODE_INPUT);
    }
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

static void espnow_send_cb(const esp_now_send_info_t *tx_info, esp_now_send_status_t status)
{
    if (tx_info == NULL)
    {
        ESP_LOGE(TAG, "Send cb arg error");
        return;
    }

    ESP_LOGI(TAG, "Send data to " MACSTR " with status: %s", MAC2STR(tx_info->des_addr), status == ESP_NOW_SEND_SUCCESS ? "Success" : "Fail");
}

void espnow_data_prepare(espnow_send_param_t *send_param)
{
    espnow_data_t *buf = (espnow_data_t *)send_param->buffer;

    printf("Prepare data to send, len: %d\n", send_param->len);
    printf("Expected data length: %d\n", sizeof(espnow_data_t));
    assert(send_param->len >= sizeof(espnow_data_t));

    memset(buf, 0, sizeof(espnow_data_t));
    memcpy(buf->payload, OUT_REGISTER, sizeof(OUT_REGISTER));
    encrypt_data(buf->payload, sizeof(OUT_REGISTER));
}

static void send_espnow_task(void *pvParameter)
{

    ESP_LOGI(TAG, "Start sending broadcast data");

    /* Start sending broadcast ESPNOW data. */
    espnow_send_param_t *send_param = (espnow_send_param_t *)pvParameter;

    while (xQueueReceive(espnow_queue, NULL, portMAX_DELAY) == pdTRUE)
    {

        printf("Sending unencrypted data:  [ ");
        for (int i = 0; i < sizeof(OUT_REGISTER); i++)
        {
            printf("%02x ", OUT_REGISTER[i]);
        }
        printf(" ] to receiver ");

        memcpy(send_param->dest_mac, BROADCAST_MAC, ESP_NOW_ETH_ALEN);
        send_param->len = sizeof(espnow_data_t);
        espnow_data_prepare(send_param);

        if (esp_now_send(send_param->dest_mac, send_param->buffer, send_param->len) != ESP_OK)
        {
            printf("Failed to send data of size %d to " MACSTR "\n", send_param->len, MAC2STR(BROADCAST_MAC));
            ESP_LOGE(TAG, "Send error");
        }
    }
    espnow_cleanup(send_param);
}

static esp_err_t espnow_init(void)
{
    espnow_send_param_t *send_param;

    espnow_queue = xQueueCreate(ESPNOW_QUEUE_SIZE, 0);
    if (espnow_queue == NULL)
    {
        ESP_LOGE(TAG, "Create queue fail");
        return ESP_FAIL;
    }

    /* Initialize ESPNOW and register sending and receiving callback function. */
    ESP_ERROR_CHECK(esp_now_init());
    ESP_ERROR_CHECK(esp_now_register_send_cb(espnow_send_cb));
#if CONFIG_ESPNOW_ENABLE_POWER_SAVE
    ESP_ERROR_CHECK(esp_now_set_wake_window(CONFIG_ESPNOW_WAKE_WINDOW));
    ESP_ERROR_CHECK(esp_wifi_connectionless_module_set_wake_interval(CONFIG_ESPNOW_WAKE_INTERVAL));
#endif
    /* Set primary master key. */
    ESP_ERROR_CHECK(esp_now_set_pmk((uint8_t *)CONFIG_ESPNOW_PMK));

    /* Add broadcast peer information to peer list. */
    esp_now_peer_info_t *peer = malloc(sizeof(esp_now_peer_info_t));
    if (peer == NULL)
    {
        ESP_LOGE(TAG, "Malloc peer information fail");
        vQueueDelete(espnow_queue);
        espnow_queue = NULL;
        esp_now_deinit();
        return ESP_FAIL;
    }
    memset(peer, 0, sizeof(esp_now_peer_info_t));
    peer->channel = CONFIG_ESPNOW_CHANNEL;
    peer->ifidx = ESPNOW_WIFI_IF;
    peer->encrypt = false;
    memcpy(peer->peer_addr, BROADCAST_MAC, ESP_NOW_ETH_ALEN);
    ESP_ERROR_CHECK(esp_now_add_peer(peer));
    free(peer);

    /* Initialize sending parameters. */
    send_param = malloc(sizeof(espnow_send_param_t));
    if (send_param == NULL)
    {
        ESP_LOGE(TAG, "Malloc send parameter fail");
        vQueueDelete(espnow_queue);
        espnow_queue = NULL;
        esp_now_deinit();
        return ESP_FAIL;
    }
    memset(send_param, 0, sizeof(espnow_send_param_t));
    send_param->delay = CONFIG_ESPNOW_SEND_DELAY;
    send_param->len = CONFIG_ESPNOW_SEND_LEN;
    send_param->buffer = (uint8_t *)&send_buffer;
    memcpy(send_param->dest_mac, BROADCAST_MAC, ESP_NOW_ETH_ALEN);
    xTaskCreate(send_espnow_task, "send_task", 2048, send_param, 4, NULL);

    return ESP_OK;
}

static void espnow_cleanup(espnow_send_param_t *send_param)
{
    free(send_param);
    vQueueDelete(espnow_queue);
    espnow_queue = NULL;
    esp_now_deinit();
}

void app_main(void)
{
    ESP_LOGI(TAG, "ESP32 Sender Start");
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND)
    {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);
    falling_edge_queue = xQueueCreate(FALLING_EDGE_QUEUE_SIZE, 0);
    if (falling_edge_queue == NULL)
    {
        ESP_LOGE(TAG, "Create falling edge queue fail");
        return;
    }
    init_crypto();
    gpio_init();
    wifi_init();
    init_memory();
    espnow_init();
    init_clock_timer();
    ESP_LOGI(TAG, "INITIALIZATION COMPLETE, ENTERING MAIN LOOP");


}
