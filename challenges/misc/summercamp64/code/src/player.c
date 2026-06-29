#include "player.h"
#include "gametimer.h"
#include "interactive.h"
#include <math.h>

player_data_t player_data;
static const float INTERACTION_DISTANCE = 16.0f;

static bool has_hitbox(const world_object_t *obj)
{
    switch (obj->type)
    {
    case GROUND:
    case PLATFORM:
    case HAZARD:
    case NANOBOT:
    case VICTORY_FLAG:
    case FACTORY:
        return obj->width > 0 && obj->height > 0;
    default:
        return false;
    }
}

static bool player_intersects_object(const player_t *player, const world_object_t *obj)
{
    if (!has_hitbox(obj))
    {
        return false;
    }

    float player_left = player->x;
    float player_right = player->x + player->width;
    float player_top = player->y;
    float player_bottom = player->y + player->height;

    float obj_left = obj->x;
    float obj_right = obj->x + obj->width;
    float obj_top = obj->y;
    float obj_bottom = obj->y + obj->height;

    return player_right > obj_left && player_left < obj_right &&
           player_bottom > obj_top && player_top < obj_bottom;
}

static bool platform_blocks_from_above(const player_t *player, const world_object_t *obj, float previous_y)
{
    if (obj->type != PLATFORM)
    {
        return true;
    }

    float previous_bottom = previous_y + player->height;
    return previous_bottom <= obj->y;
}

static bool hit_object_from_side(const player_t *player, const world_object_t *obj, float previous_x)
{
    float previous_left = previous_x;
    float previous_right = previous_x + player->width;

    if (previous_right <= obj->x && player->velocity_x > 0)
    {
        return true;
    }

    if (previous_left >= obj->x + obj->width && player->velocity_x < 0)
    {
        return true;
    }

    return false;
}

static float get_edge_distance_to_object(const player_t *player, const world_object_t *obj)
{
    float player_left = player->x;
    float player_right = player->x + player->width;
    float player_top = player->y;
    float player_bottom = player->y + player->height;

    float obj_left = obj->x;
    float obj_right = obj->x + obj->width;
    float obj_top = obj->y;
    float obj_bottom = obj->y + obj->height;

    float x_gap = 0.0f;
    if (player_right < obj_left)
    {
        x_gap = obj_left - player_right;
    }
    else if (obj_right < player_left)
    {
        x_gap = player_left - obj_right;
    }

    float y_gap = 0.0f;
    if (player_bottom < obj_top)
    {
        y_gap = obj_top - player_bottom;
    }
    else if (obj_bottom < player_top)
    {
        y_gap = player_top - obj_bottom;
    }

    return sqrtf((x_gap * x_gap) + (y_gap * y_gap));
}

static interactive_object_t *find_nearby_interactive(const player_t *player)
{
    interactive_object_t *closest = NULL;
    float closest_distance = 0.0f;

    interactive_object_t *interactive_obj = interactive_state.interactive_objects;
    while (interactive_obj)
    {
        if (interactive_obj->object)
        {
            float distance = get_edge_distance_to_object(player, interactive_obj->object);
            if (distance < INTERACTION_DISTANCE && (!closest || distance < closest_distance))
            {
                closest = interactive_obj;
                closest_distance = distance;
            }
        }
        interactive_obj = interactive_obj->next_interactive;
    }

    return closest;
}

player_t *player_init(player_index_t player_index, int init_x, int init_y)
{
    char sprite_name[16];
    sprintf(sprite_name, "player_%d", player_index + 1);
    sprite_t *sprite = NULL;
    load_sprite(sprite_name, &sprite);
    player_t *const player = malloc(sizeof(player_t));
    player->sprite = sprite;
    player->width = sprite->width / sprite->hslices;
    player->height = sprite->height / sprite->vslices;
    player->state = PLAYER_ALIVE;
    player->x = init_x - (player->width / 2);
    player->y = init_y - (player->height / 2);
    player->velocity_x = 0;
    player->velocity_y = 0;
    player->facing_right = true;
    player->on_ground = false;
    player->coyote_timer = 0;
    player->jump_buffer_timer = 0;
    player->index = player_index;
    player->port = (joypad_port_t)player_index;
    player->attacking = false;
    player->current_attack_frame = 0;
    player->attack_ticks_since_last_frame_change = 0;
    player->attack_cooldown_ticks = 0;
    return player;
}

void update_player_position(player_t *player, world_t *world)
{
    if (player->state == PLAYER_DEAD || player->state == PLAYER_FINISHED)
    {
        return;
    }

    if (player->x < 0 || player->x + player->width > 320 || player->y + player->height > 240)
    {
        player->state = PLAYER_DEAD;
        return;
    }
    if (interactive_state.current_interactive)
    {
        return;
    }
    if (player->coyote_timer > 0)
    {
        player->coyote_timer--;
    }

    float previous_x = player->x;
    float previous_y = player->y;
    player->x += player->velocity_x;
    world_object_t *obj = world->objects;
    while (obj)
    {
        if (!player_intersects_object(player, obj))
        {
            obj = obj->next_object;
            continue;
        }
        if (obj->type == VICTORY_FLAG)
        {
            victory_flag_reach(player->index);
            player->state = PLAYER_FINISHED;
            return;
        }
        if (is_hazard(obj))
        {
            player->state = PLAYER_DEAD;
            return;
        }

        if (obj->type == GROUND)
        {
            float previous_left = previous_x;
            float previous_right = previous_x + player->width;

            if (player->velocity_x > 0 && previous_right <= obj->x)
            {
                player->x = obj->x - player->width;
                player->state = PLAYER_DEAD; // remove this line if you want blocking instead of death
                return;
            }

            if (player->velocity_x < 0 && previous_left >= obj->x + obj->width)
            {
                player->x = obj->x + obj->width;
                player->state = PLAYER_DEAD; // remove this line if you want blocking instead of death
                return;
            }
        }

        if (obj->type != PLATFORM && player->velocity_x != 0 && hit_object_from_side(player, obj, previous_x))
        {
            player->state = PLAYER_DEAD;
            return;
        }
        obj = obj->next_object;
    }

    player->velocity_y += GRAVITY;
    if (player->velocity_y > MAX_FALL_SPEED)
    {
        player->velocity_y = MAX_FALL_SPEED;
    }

    player->on_ground = false;
    player->y += player->velocity_y;

    obj = world->objects;

    while (obj)
    {
        if (!player_intersects_object(player, obj))
        {
            obj = obj->next_object;
            continue;
        }
        if (obj->type == VICTORY_FLAG)
        {
            victory_flag_reach(player->index);
            player->state = PLAYER_FINISHED;
            return;
        }

        if (is_hazard(obj))
        {
            player->state = PLAYER_DEAD;
            return;
        }
        if (player->velocity_y > 0)
        {
            if (!platform_blocks_from_above(player, obj, previous_y))
            {
                obj = obj->next_object;
                continue;
            }

            player->y = obj->y - player->height;
            player->velocity_y = 0;
            player->on_ground = true;
            player->coyote_timer = 6;
        }
        else if (player->velocity_y < 0 && obj->type != PLATFORM)
        {
            player->y = obj->y + obj->height;
            player->velocity_y = 0;
        }
        obj = obj->next_object;
    }
}

result_t player_try_interact(player_t *player)
{
    result_t result = {.success = false};

    if (!player)
    {
        snprintf(result.error_message, sizeof(result.error_message), "Invalid player");
        return result;
    }

    interactive_object_t *interactive_obj = find_nearby_interactive(player);
    if (!interactive_obj)
    {
        snprintf(result.error_message, sizeof(result.error_message), "No interactive object in range");
        return result;
    }

    return interact(player, interactive_obj);
}

void player_draw(player_t *player)
{
    if (player->state == PLAYER_DEAD)
    {
        return;
    }

    if (player->state == PLAYER_FINISHED)
    {
        float angle = (float)(gametimer_get_ticks() % 60) * (2.0f * 3.14159265f / 60.0f);
        rdpq_sprite_blit(player->sprite, player->x, player->y, &(rdpq_blitparms_t){
            .flip_x = !player->facing_right,
            .cx = player->width / 2,
            .cy = player->height / 2,
            .theta = angle,
        });
        return;
    }

    if (player->facing_right)
    {
        rdpq_sprite_blit(player->sprite, player->x, player->y, NULL);
    }
    else
    {
        rdpq_sprite_blit(player->sprite, player->x, player->y, &(rdpq_blitparms_t){.flip_x = true});
    }
}

bool is_hazard(const world_object_t *obj)
{
    return obj->type == HAZARD || obj->type == NANOBOT;
}
