#ifndef __SC_ATTACKS_H
#define __SC_ATTACKS_H

#include "player.h"
#include "world.h"
#include "helper.h"
#include "nanobot.h"
#include "factory.h"
#include "sfx.h"
typedef struct attack_sprite_info_s
{
    sprite_t *sprites[5];
} attack_sprite_info_t;

result_t load_attacks();

void update_attacks(player_t *player, player_t *target_player, world_t *world);
void attack_draw(player_t *player);
void free_attacks(void);
bool intersects_attack(const world_object_t *obj, player_t *player);

#endif // __SC_ATTACKS_H
