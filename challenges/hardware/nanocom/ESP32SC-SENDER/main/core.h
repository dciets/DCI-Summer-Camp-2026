#ifndef CORE_H
#define CORE_H

#define ESPNOW_QUEUE_SIZE 10
#define FALLING_EDGE_QUEUE_SIZE 20

#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

extern QueueHandle_t espnow_queue;
extern QueueHandle_t falling_edge_queue;

#endif
