#ifndef __SC_VICTORY_FLAG_H
#define __SC_VICTORY_FLAG_H
#include "world.h"
#include <libdragon.h>
#include "helper.h"
#include "gamestate.h"

typedef struct victory_flag_state_s
{
    int reached;
    bool reached_players[2];
    world_object_t *object;
    sprite_t *original_sprite;
    sprite_t *sprites[4];
    int current_sprite_index;
    int ticks_since_last_frame_change;
} victory_flag_state_t;

result_t victory_flag_init(world_t *world);
int victory_flag_check();
result_t load_sprites();
result_t victory_flag_reach(int player_index);
void update_victory_flag_state();
void free_victory_flag_state();
#endif // __SC_VICTORY_FLAG_H
