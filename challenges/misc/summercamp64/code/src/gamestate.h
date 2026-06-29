#ifndef __SC_GAMESTATE_H
#define __SC_GAMESTATE_H

#include "world.h"
#include "sfx.h"

typedef struct player_s player_t;

typedef struct game_state_s
{
    player_t *player;
    player_t *player2;
    load_world_result_t world_result;
    world_t *world;
    bool waiting_for_reset;
    bool aquired_weapon;
    bool aquired_weapon2;
    bool world_completed;
    bool print_flag;
    bool print_fake;
    int ticks_since_flag_printed;
    int current_level;
    bool multiplayer_mode_unlocked;
    bool game_finished;
    bool traitor;
    bool played_death_sfx;
    sfx_id_t current_music;
    int ticks_left_in_glitch;
} game_state_t;

extern game_state_t game_state;

int get_number_of_players();
#endif // __SC_GAMESTATE_H
