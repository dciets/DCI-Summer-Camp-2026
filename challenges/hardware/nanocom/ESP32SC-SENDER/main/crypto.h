#ifndef CRYPTO_H
#define CRYPTO_H

#include "esp_random.h"
#include "stdio.h"
extern uint8_t random_entropy[105];
extern uint8_t current_entropy_index;


void init_crypto();
uint8_t next_random_byte();

void encrypt_data(uint8_t *data, size_t len);
void xor(uint8_t *data, const uint8_t *key, size_t len, size_t key_len);

#endif