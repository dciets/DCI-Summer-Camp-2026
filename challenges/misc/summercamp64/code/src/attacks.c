#include "attacks.h"
#include "gamestate.h"

attack_sprite_info_t attack_sprite_info;
static const int FRAME_DURATION = 1;
static const int ATTACK_COOLDOWN_TICKS = 5;
static const int NANOBOT_INVULNERABILITY_TICKS = 23;
static const int FACTORY_INVULNERABILITY_TICKS = 15;
static void apply_player_attack(player_t *attacker, player_t *target_player)
{
    if (!target_player || target_player->state != PLAYER_ALIVE)
    {
        return;
    }

    world_object_t target_object = {
        .x = target_player->x,
        .y = target_player->y,
        .width = target_player->width,
        .height = target_player->height,
    };

    if (!intersects_attack(&target_object, attacker))
    {
        return;
    }

    target_player->state = PLAYER_DEAD;
    if (attacker->index == PLAYER_2 && target_player->index == PLAYER_1 && strcmp(player_data.player_name, TRAITOR_NAME) == 0)
    {
        game_state.traitor = true;
    }
    else if (attacker->index == PLAYER_1 && target_player->index == PLAYER_2 && strcmp(player_data.player2_name, TRAITOR_NAME) == 0)
    {
        game_state.traitor = true;
    }
}

result_t load_attacks()
{
    const char *attack_sprite_names[5] = {
        "swoosh_1",
        "swoosh_2",
        "swoosh_3",
        "swoosh_4",
        "swoosh_5",
    };

    for (int i = 0; i < 5; i++)
    {
        result_t res = load_sprite(attack_sprite_names[i], &attack_sprite_info.sprites[i]);
        if (!res.success)
        {
            return res;
        }
    }

    return (result_t){.success = true};
}

void update_attacks(player_t *player, player_t *target_player, world_t *world)
{
    if (player->state != PLAYER_ALIVE)
    {
        return;
    }
    if (!player->attacking)
    {
        if (player->attack_cooldown_ticks > 0)
        {
            player->attack_cooldown_ticks--;
        }
        return;
    }
    player->attack_ticks_since_last_frame_change++;
    if (player->attack_ticks_since_last_frame_change >= FRAME_DURATION)
    {
        player->current_attack_frame++;
        if (player->current_attack_frame >= 5)
        {
            player->attacking = false;
            player->current_attack_frame = 0;
            player->attack_ticks_since_last_frame_change = 0;
            player->attack_cooldown_ticks = ATTACK_COOLDOWN_TICKS;
            return;
        }
        player->attack_ticks_since_last_frame_change = 0;
    }

    if (player->current_attack_frame < 2)
    {
        return;
    }

    apply_player_attack(player, target_player);

    nanobot_t *nanobot = nanobots;
    while (nanobot)
    {
        if (intersects_attack(nanobot->object, player) && nanobot->invulnerability_ticks <= 0 && nanobot->remaining_life > 0)
        {
            nanobot->remaining_life -= 1;
            nanobot->invulnerability_ticks = NANOBOT_INVULNERABILITY_TICKS;
            sfx_play(SFX_HIT);
        }
        nanobot = nanobot->next_nanobot;
    }
    if (!factory_state)
    {
        return;
    }

    factory_state_t *factory = factory_state;
    while (factory)
    {

        if (intersects_attack(factory->object, player) && factory->invulnerability_ticks <= 0 && factory->remaining_health > 0)
        {
            factory->remaining_health -= 1;
            factory->invulnerability_ticks = FACTORY_INVULNERABILITY_TICKS;
            sfx_play(SFX_HIT);
        }

        factory = factory->next_factory;
    }
}
bool intersects_attack(const world_object_t *obj, player_t *player)
{
    if (!player->attacking)
    {
        return false;
    }

    float attack_x = player->facing_right ? player->x + player->width : player->x - 16;
    float attack_y = player->y + player->height / 2 - 8;

    float attack_left = attack_x;
    float attack_right = attack_x + 16;
    float attack_top = attack_y;
    float attack_bottom = attack_y + 16;

    float obj_left = obj->x;
    float obj_right = obj->x + obj->width;
    float obj_top = obj->y;
    float obj_bottom = obj->y + obj->height;

    return attack_right > obj_left && attack_left < obj_right &&
           attack_bottom > obj_top && attack_top < obj_bottom;
}
void attack_draw(player_t *player)
{
    if (!player->attacking)
    {
        return;
    }

    sprite_t *attack_sprite = attack_sprite_info.sprites[player->current_attack_frame];
    float attack_x = player->facing_right ? player->x + player->width : player->x - 16;
    float attack_y = player->y + player->height / 2 - 8;

    rdpq_sprite_blit(attack_sprite, attack_x, attack_y, player->facing_right ? NULL : &(rdpq_blitparms_t){.flip_x = true});
}
