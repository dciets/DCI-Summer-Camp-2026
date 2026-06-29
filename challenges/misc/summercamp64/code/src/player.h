#ifndef __SC_PLAYER_H
#define __SC_PLAYER_H

#include <libdragon.h>
#include "world.h"
#include "victory_flag.h"
typedef enum
{
    PLAYER_1,
    PLAYER_2,
} player_index_t;

typedef enum
{
    PLAYER_ALIVE,
    PLAYER_DEAD,
    PLAYER_FINISHED,
} player_state_t;

typedef struct player_s
{
    sprite_t *sprite;
    int width;
    int height;
    player_state_t state;
    float x;
    float y;
    float velocity_x;
    float velocity_y;
    bool facing_right;
    bool on_ground;

    int coyote_timer;
    int jump_buffer_timer;

    player_index_t index;
    joypad_port_t port;

    bool attacking;
    int current_attack_frame;
    int attack_ticks_since_last_frame_change;
    int attack_cooldown_ticks;

} player_t;

typedef struct player_data_s
{
    char player_name[MAX_ENTRY_SIZE + 1];
    char player2_name[MAX_ENTRY_SIZE + 1];
} player_data_t;

extern player_data_t player_data;

static const float WALK_SPEED = 2.2f;
static const float RUN_SPEED = 3.2f;

static const float GROUND_ACCEL = 0.35f;
static const float AIR_ACCEL = 0.18f;

static const float GROUND_FRICTION = 0.25f;
static const float AIR_FRICTION = 0.08f;

static const float GRAVITY = 0.35f;
static const float MAX_FALL_SPEED = 6.5f;

static const float JUMP_SPEED = -5.8f;
static const float FAST_FALL_EXTRA = 0.35f;

player_t *player_init(player_index_t player_index, int start_x, int start_y);
void set_player_name(player_t *player);
void update_player_position(player_t *player, world_t *world);
result_t player_try_interact(player_t *player);
void player_draw(player_t *player);
bool is_hazard(const world_object_t *obj);
#endif
