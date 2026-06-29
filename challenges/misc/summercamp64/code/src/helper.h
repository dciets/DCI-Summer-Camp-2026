#ifndef __SC_HELPER_H
#define __SC_HELPER_H
#include <libdragon.h>
#include <stddef.h>

#define MAX_ENTRY_SIZE 12
#define TRAITOR_NAME "CLAUDEGPT"
typedef struct result_s
{
    bool success;
    char error_message[128];
} result_t;

result_t load_sprite(const char *sprite_name, sprite_t **out_sprite);
char *decode(const unsigned char *encoded_str, size_t length);
#endif // __SC_HELPER_H
