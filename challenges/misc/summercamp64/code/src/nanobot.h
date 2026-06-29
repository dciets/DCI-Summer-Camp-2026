#ifndef __SC_NANOBOT_H
#define __SC_NANOBOT_H

#include <libdragon.h>
#include "helper.h"
#include "player.h"
#include "world.h"

typedef struct nanobot_s
{
    world_object_t *object;
    int object_id;
    sprite_t *sprite;
    float x;
    float y;
    float velocity_x;
    float velocity_y;
    int width;
    int height;
    int remaining_life;
    int initial_life;
    bool on_ground;
    bool has_seen_player;
    world_object_t *supporting_object;
    int supporting_object_id;
    int invulnerability_ticks;
    int last_support_x;
    int move_direction;
    struct nanobot_s *next_nanobot;
} nanobot_t;

extern nanobot_t *nanobots;
extern int num_nanobots;
extern sprite_t *nanobot_sprites[3];

result_t register_nanobots(world_t *world);
void update_nanobots(player_t *player, player_t *player2, world_t *world);
void draw_nanobots(void);
void free_nanobots(void);
result_t load_nanobot_sprites(void);
result_t add_nanobot(world_object_t *obj, world_t *world);
nanobot_t *get_last_nanobot(void);
result_t remove_nanobot(nanobot_t *nanobot, world_t *world);
#endif // __SC_NANOBOT_H
