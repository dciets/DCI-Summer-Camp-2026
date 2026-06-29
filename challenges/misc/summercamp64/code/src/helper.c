
#include "helper.h"
#include <string.h>

#define SPRITE_CACHE_CAPACITY 64

typedef struct cached_sprite_s
{
    char name[64];
    sprite_t *sprite;
} cached_sprite_t;

static cached_sprite_t g_sprite_cache[SPRITE_CACHE_CAPACITY];
static int g_sprite_cache_count = 0;
static const unsigned char KEY[] = {0x45, 0x82, 0x19, 0xBA, 0x3C, 0x7E, 0x9C, 0x2A, 0x99, 0xA3, 0x4F, 0x01, 0x11};
static char DECODE_BUFFER_RING[32][256];
static size_t g_decode_buffer_index = 0;

result_t load_sprite(const char *sprite_name, sprite_t **out_sprite)    
{
    for (int i = 0; i < g_sprite_cache_count; i++)
    {
        if (strcmp(g_sprite_cache[i].name, sprite_name) == 0)
        {
            *out_sprite = g_sprite_cache[i].sprite;
            return (result_t){.success = true};
        }
    }

    if (g_sprite_cache_count >= SPRITE_CACHE_CAPACITY)
    {
        result_t result = {0};
        result.success = false;
        snprintf(result.error_message, sizeof(result.error_message), "Sprite cache is full");
        return result;
    }

    char sprite_path[64];
    snprintf(sprite_path, sizeof(sprite_path), "rom:/gfx/%s.sprite", sprite_name);
    sprite_t *sprite = sprite_load(sprite_path);
    if (!sprite)
    {
        result_t result = {0};
        result.success = false;
        snprintf(result.error_message, sizeof(result.error_message), "Failed to load UI sprite: %s", sprite_path);
        return result;
    }
    snprintf(g_sprite_cache[g_sprite_cache_count].name, sizeof(g_sprite_cache[g_sprite_cache_count].name), "%s", sprite_name);
    g_sprite_cache[g_sprite_cache_count].sprite = sprite;
    g_sprite_cache_count++;

    *out_sprite = sprite;
    return (result_t){.success = true};
}

char *decode(const unsigned char *encoded_str, size_t length)
{
    char *decoded = DECODE_BUFFER_RING[g_decode_buffer_index];
    g_decode_buffer_index = (g_decode_buffer_index + 1) % (sizeof(DECODE_BUFFER_RING) / sizeof(DECODE_BUFFER_RING[0]));

    if (length > sizeof(DECODE_BUFFER_RING[0]))
    {
        length = sizeof(DECODE_BUFFER_RING[0]);
    }

    for (size_t i = 0; i < length; i++)
    {
        decoded[i] = (char)(encoded_str[i] ^ KEY[i % sizeof(KEY)]);
    }
    return decoded;
}
