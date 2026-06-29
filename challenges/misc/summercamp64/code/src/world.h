#ifndef __SC_WORLD_H
#define __SC_WORLD_H

#include <libdragon.h>
#include "gfx.h"
#include "helper.h"

#ifndef DIFFERENT_SPRITE_COUNT
#define DIFFERENT_SPRITE_COUNT 0
#endif

#define NUM_DIFFERENT_SPRITES DIFFERENT_SPRITE_COUNT

typedef struct world_file_header_s
{
    char magic[4]; // "SCWL"
    uint32_t player_start_x;
    uint32_t player_start_y;
    uint32_t player2_start_x;
    uint32_t player2_start_y;
    char bg_sprite_name[32];
    uint32_t num_objects;
} world_file_header_t;

typedef struct world_object_file_entry_s
{
    uint32_t id;
    uint32_t x;
    uint32_t y;
    uint32_t width;
    uint32_t height;
    char sprite_name[32];
    uint32_t type;
} world_object_file_entry_t;

typedef enum object_type_e
{
    GROUND,
    PLATFORM,
    HAZARD,
    VICTORY_FLAG,
    NANOBOT,
    FACTORY,
    INTERACTIVE,
    DECORATION,
} object_type_t;

typedef struct world_object_s
{
    uint32_t id;
    sprite_t *sprite;
    uint32_t x;
    uint32_t y;
    uint32_t height;
    uint32_t width;
    object_type_t type;
    void *properties;
    struct world_object_s *next_object;
} world_object_t;

typedef struct world_s
{
    world_object_t *objects;
    int num_objects;
    int player_start_x;
    int player_start_y;
    int player2_start_x;
    int player2_start_y;
    sprite_t *bg_sprite;
    bool world_completed;
} world_t;

typedef struct load_world_result_s
{
    bool success;
    world_t *world;
    char error_message[128];
} load_world_result_t;

typedef struct platform_properties_s
{
    int platform_id;
    int platform_size;
    int is_moving;
    int move_range;
    int move_speed;
} platform_properties_t;

typedef struct nanobot_properties_s
{
    int move_speed;
    int lives;
} nanobot_properties_t;

typedef struct factory_properties_s
{
    int max_amount_of_nanobots_per_wave;
    int min_amount_of_nanobots_per_wave;
    int max_ticks_between_spawns;
    int min_ticks_between_spawns;
    int max_ticks_between_waves;
    int min_ticks_between_waves;
    int max_nanobot_life;
    int min_nanobot_life;
    int max_nanobot_move_speed;
    int min_nanobot_move_speed;
    int life;
} factory_properties_t;

typedef struct interactive_properties_s
{
    int interactive_id;
} interactive_properties_t;
load_world_result_t load_world(const char *world_name);
void world_free(world_t *world);
void world_draw(world_t *world);
bool has_properties_for_object_type(object_type_t type);
result_t set_properties(world_object_t *obj, int file);
world_object_t *get_last_world_object(world_t *world);
int get_unique_object_id(world_t *world);
result_t remove_world_object(world_object_t *obj, world_t *world);
#endif // __SC_WORLD_H
