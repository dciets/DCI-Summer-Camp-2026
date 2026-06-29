#include "crypto.h"

uint8_t random_entropy[105] = {0};
uint8_t current_entropy_index = 0;

void init_crypto()
{
    esp_fill_random(random_entropy, sizeof(random_entropy));
}
uint8_t next_random_byte()
{
    uint8_t byte = random_entropy[current_entropy_index];
    current_entropy_index = (current_entropy_index + 1) % sizeof(random_entropy);
    return byte;
}
void encrypt_data(uint8_t *data, size_t len)
{
    uint8_t key[32] = {0};
    for (size_t i = 0; i < sizeof(key); i++)
    {
        key[i] = next_random_byte();
    }
    printf("Encrypting data with key: [ ");
    for (size_t i = 0; i < sizeof(key); i++)
    {
        printf("%02x ", key[i]);
    }
    printf("]\n");
    xor(data, key, len, sizeof(key));
}
void xor(uint8_t *data, const uint8_t *key, size_t len, size_t key_len)
{
    for (size_t i = 0; i < len; i++)
    {
        data[i] ^= key[i % key_len];
    }
}