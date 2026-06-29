#include "nanobot.h"
#include "factory.h"
#include "platform.h"

nanobot_t *nanobots;
int num_nanobots;

sprite_t *nanobot_sprites[3];

result_t load_nanobot_sprites()
{
    const char *nanobot_sprite_names[3] = {
        "nanobot_1",
        "nanobot_damaged_1",
        "nanobot_strong_1",
    };

    for (int i = 0; i < 3; i++)
    {
        result_t res = load_sprite(nanobot_sprite_names[i], &nanobot_sprites[i]);
        if (!res.success)
        {
            return res;
        }
    }

    return (result_t){.success = true};
}
static bool nanobot_has_hitbox(const world_object_t *obj)
{
    switch (obj->type)
    {
    case GROUND:
    case PLATFORM:
        return obj->width > 0 && obj->height > 0;
    default:
        return false;
    }
}

static bool nanobot_side_blocks(const world_object_t *obj)
{
    return obj->type == GROUND;
}

static const platform_properties_t *get_platform_properties_const(const world_object_t *obj)
{
    if (!obj || obj->type != PLATFORM || !obj->properties)
    {
        return NULL;
    }

    return (const platform_properties_t *)obj->properties;
}

static bool nanobot_intersects_object(const nanobot_t *nanobot, const world_object_t *obj)
{
    if (!nanobot_has_hitbox(obj))
    {
        return false;
    }

    float nanobot_left = nanobot->x;
    float nanobot_right = nanobot->x + nanobot->width;
    float nanobot_top = nanobot->y;
    float nanobot_bottom = nanobot->y + nanobot->height;

    float obj_left = obj->x;
    float obj_right = obj->x + obj->width;
    float obj_top = obj->y;
    float obj_bottom = obj->y + obj->height;

    return nanobot_right > obj_left && nanobot_left < obj_right &&
           nanobot_bottom > obj_top && nanobot_top < obj_bottom;
}

static bool platform_blocks_from_above(const nanobot_t *nanobot, const world_object_t *obj, float previous_y)
{
    if (obj->type != PLATFORM)
    {
        return true;
    }

    float previous_bottom = previous_y + nanobot->height;
    return previous_bottom <= obj->y;
}

static nanobot_properties_t *get_nanobot_properties(world_object_t *obj)
{
    if (!obj || obj->type != NANOBOT || !obj->properties)
    {
        return NULL;
    }

    return (nanobot_properties_t *)obj->properties;
}

static void sync_nanobot_object_position(nanobot_t *nanobot)
{
    nanobot->object->x = (int)nanobot->x;
    nanobot->object->y = (int)nanobot->y;
}

static void apply_support_motion(nanobot_t *nanobot)
{
    if (!nanobot->on_ground || !nanobot->supporting_object || nanobot->supporting_object->type != PLATFORM)
    {
        return;
    }

    int delta_x = (int)nanobot->supporting_object->x - nanobot->last_support_x;
    nanobot->x += delta_x;
}

static bool get_support_bounds(const nanobot_t *nanobot, const world_t *world, float *out_left, float *out_right)
{
    if (!nanobot->supporting_object)
    {
        return false;
    }

    float left = nanobot->supporting_object->x;
    float right = nanobot->supporting_object->x + nanobot->supporting_object->width;
    const platform_properties_t *support_props = get_platform_properties_const(nanobot->supporting_object);
    bool expanded = true;
    while (expanded)
    {
        expanded = false;
        world_object_t *obj = world->objects;
        while (obj)
        {
            if (!nanobot_has_hitbox(obj))
            {
                obj = obj->next_object;
                continue;
            }

            bool same_support = false;
            if (support_props)
            {
                const platform_properties_t *props = get_platform_properties_const(obj);
                same_support = props && props->platform_id == support_props->platform_id;
            }
            else
            {
                if (obj->type != GROUND && obj->type != PLATFORM)
                {
                    obj = obj->next_object;
                    continue;
                }

                float vertical_delta = fabsf((float)obj->y - (float)nanobot->supporting_object->y);
                float top_delta = fabsf((float)(obj->y + obj->height) - (float)(nanobot->supporting_object->y + nanobot->supporting_object->height));
                same_support = vertical_delta < 2.0f && top_delta < 2.0f;
            }

            if (!same_support)
            {
                obj = obj->next_object;
                continue;
            }

            float obj_left = obj->x;
            float obj_right = obj->x + obj->width;
            float gap_left = left - obj_right;
            float gap_right = obj_left - right;

            if (obj_right > left && obj_left < right)
            {
                if (obj_left < left)
                {
                    left = obj_left;
                    expanded = true;
                }
                if (obj_right > right)
                {
                    right = obj_right;
                    expanded = true;
                }
                obj = obj->next_object;
                continue;
            }

            if (gap_left >= 0.0f && gap_left < 8.0f)
            {
                left = obj_left;
                expanded = true;
                obj = obj->next_object;
                continue;
            }

            if (gap_right >= 0.0f && gap_right < 8.0f)
            {
                right = obj_right;
                expanded = true;
                obj = obj->next_object;
                continue;
            }
            obj = obj->next_object;
        }
    }

    *out_left = left;
    *out_right = right;
    return true;
}

static bool would_leave_support(const nanobot_t *nanobot, const world_t *world, float next_x)
{
    float left = 0;
    float right = 0;
    if (!get_support_bounds(nanobot, world, &left, &right))
    {
        return false;
    }

    float next_left = next_x;
    float next_right = next_x + nanobot->width;
    return next_left < left || next_right > right;
}

static bool player_visible_to_nanobot(const nanobot_t *nanobot, const player_t *player, const world_t *world)
{
    if (!player || player->state != PLAYER_ALIVE)
    {
        return false;
    }

    if (!nanobot->on_ground || !nanobot->supporting_object)
    {
        return false;
    }

    float player_bottom = player->y + player->height;
    float nanobot_bottom = nanobot->y + nanobot->height;
    if (fabsf(player_bottom - nanobot_bottom) > 12.0f)
    {
        return false;
    }

    float nanobot_center = nanobot->x + (nanobot->width / 2.0f);
    float player_center = player->x + (player->width / 2.0f);
    float min_x = nanobot_center < player_center ? nanobot_center : player_center;
    float max_x = nanobot_center > player_center ? nanobot_center : player_center;
    float ray_top = nanobot->y + 1.0f;
    float ray_bottom = nanobot->y + nanobot->height - 1.0f;

    world_object_t *obj = world->objects;
    while (obj)
    {
        if (obj == nanobot->object || obj == nanobot->supporting_object || !nanobot_has_hitbox(obj))
        {
            obj = obj->next_object;
            continue;
        }

        float obj_left = obj->x;
        float obj_right = obj->x + obj->width;
        float obj_top = obj->y;
        float obj_bottom = obj->y + obj->height;

        bool overlaps_horizontally = obj_right > min_x && obj_left < max_x;
        bool overlaps_vertically = obj_bottom > ray_top && obj_top < ray_bottom;
        if (overlaps_horizontally && overlaps_vertically)
        {
            return false;
        }
        obj = obj->next_object;
    }

    return true;
}

static const player_t *get_closest_visible_player(const nanobot_t *nanobot, player_t *player, player_t *player2, const world_t *world)
{
    const player_t *closest_player = NULL;
    float closest_distance = 0.0f;
    player_t *players[2] = {player, player2};

    for (int i = 0; i < 2; i++)
    {
        player_t *candidate = players[i];
        if (!player_visible_to_nanobot(nanobot, candidate, world))
        {
            continue;
        }

        float candidate_center = candidate->x + (candidate->width / 2.0f);
        float nanobot_center = nanobot->x + (nanobot->width / 2.0f);
        float distance = fabsf(candidate_center - nanobot_center);
        if (!closest_player || distance < closest_distance)
        {
            closest_player = candidate;
            closest_distance = distance;
        }
    }

    return closest_player;
}

static void update_nanobot_ai(nanobot_t *nanobot, player_t *player, player_t *player2, world_t *world)
{
    nanobot_properties_t *props = get_nanobot_properties(nanobot->object);
    if (!props)
    {
        nanobot->velocity_x = 0;
        return;
    }

    if (!nanobot->on_ground)
    {
        nanobot->velocity_x = 0;
        return;
    }

    const player_t *target_player = get_closest_visible_player(nanobot, player, player2, world);
    if (!nanobot->has_seen_player && target_player)
    {
        nanobot->has_seen_player = true;
    }

    float move_speed = ((float)props->move_speed) / 4.0f;
    if (!target_player)
    {
        nanobot->velocity_x = move_speed * nanobot->move_direction;
        return;
    }

    float player_center = target_player->x + (target_player->width / 2.0f);
    float nanobot_center = nanobot->x + (nanobot->width / 2.0f);
    if (player_center < nanobot_center - 1.0f)
    {
        nanobot->velocity_x = -move_speed;
        nanobot->move_direction = -1;
    }
    else if (player_center > nanobot_center + 1.0f)
    {
        nanobot->velocity_x = move_speed;
        nanobot->move_direction = 1;
    }
    else
    {
        nanobot->velocity_x = 0;
    }
}

result_t register_nanobots(world_t *world)
{
    int nanobot_count = 0;
    world_object_t *obj = world->objects;
    while (obj)
    {
        if (obj->type == NANOBOT)
        {
            nanobot_count++;
        }
        obj = obj->next_object;
    }

    if (nanobot_count == 0)
    {
        free_nanobots();
        return (result_t){.success = true};
    }

    int index = 0;
    obj = world->objects;
    nanobot_t *last_nanobot = NULL;
    while (obj)
    {
        if (obj->type != NANOBOT)
        {
            obj = obj->next_object;
            continue;
        }

        nanobot_properties_t *props = get_nanobot_properties(obj);
        if (!props)
        {
            result_t result = {0};
            result.success = false;
            snprintf(result.error_message, sizeof(result.error_message), "Nanobot object is missing properties");
            return result;
        }

        nanobot_t *nanobot = malloc(sizeof(nanobot_t));
        if (!nanobot)
        {
            result_t result = {0};
            result.success = false;
            snprintf(result.error_message, sizeof(result.error_message), "Failed to allocate nanobot");
            return result;
        }
        if (!nanobots)
        {
            nanobots = nanobot;
            last_nanobot = nanobots;
        }
        else
        {
            last_nanobot->next_nanobot = nanobot;
            last_nanobot = nanobot;
        }
        nanobot->object = obj;
        nanobot->object_id = obj->id;
        nanobot->sprite = obj->sprite;
        nanobot->x = obj->x;
        nanobot->y = obj->y;
        nanobot->velocity_x = 0;
        nanobot->velocity_y = 0;
        nanobot->width = obj->width;
        nanobot->height = obj->height;
        nanobot->remaining_life = props->lives;
        nanobot->initial_life = props->lives;
        nanobot->on_ground = false;
        nanobot->has_seen_player = false;
        nanobot->supporting_object = NULL;
        nanobot->invulnerability_ticks = 0;
        nanobot->supporting_object_id = 0;
        nanobot->last_support_x = obj->x;
        nanobot->move_direction = 1;
        nanobot->next_nanobot = NULL;
        obj = obj->next_object;
    }

    num_nanobots = nanobot_count;
    return (result_t){.success = true};
}

result_t register_nanobot(world_object_t *nanobot)
{

    nanobot_t *nanobot_struct = malloc(sizeof(nanobot_t));
    if (!nanobot_struct)
    {
        result_t result = {0};
        result.success = false;
        snprintf(result.error_message, sizeof(result.error_message), "Failed to allocate nanobot");
        return result;
    }

    nanobot_t *last_nanobot = get_last_nanobot();
    if (last_nanobot)
    {
        last_nanobot->next_nanobot = nanobot_struct;
    }
    else
    {
        nanobots = nanobot_struct;
    }
    nanobot_struct->object = nanobot;
    nanobot_struct->object_id = nanobot->id;
    nanobot_struct->sprite = nanobot->sprite;
    nanobot_struct->x = nanobot->x;
    nanobot_struct->y = nanobot->y;
    nanobot_struct->velocity_x = 0;
    nanobot_struct->velocity_y = 0;
    nanobot_struct->width = nanobot->width;
    nanobot_struct->height = nanobot->height;
    nanobot_properties_t *props = get_nanobot_properties(nanobot);
    if (!props)
    {
        result_t result = {0};
        result.success = false;
        snprintf(result.error_message, sizeof(result.error_message), "Nanobot object is missing properties");
        return result;
    }
    nanobot_struct->remaining_life = props->lives;
    nanobot_struct->initial_life = props->lives;
    nanobot_struct->on_ground = false;
    nanobot_struct->has_seen_player = false;
    nanobot_struct->supporting_object = NULL;
    nanobot_struct->supporting_object_id = 0;
    nanobot_struct->invulnerability_ticks = 0;
    nanobot_struct->last_support_x = nanobot->x;
    nanobot_struct->move_direction = 1;
    nanobot_struct->next_nanobot = NULL;

    num_nanobots++;
    result_t result = {0};
    result.success = true;
    return result;
}

nanobot_t *get_last_nanobot(void)
{
    nanobot_t *current = nanobots;
    while (current && current->next_nanobot)
    {
        current = current->next_nanobot;
    }
    return current;
}
void update_nanobots(player_t *player, player_t *player2, world_t *world)
{
    nanobot_t *nanobot = nanobots;
    while (nanobot)
    {
        if (nanobot->remaining_life <= 0)
        {
            nanobot_t *next = nanobot->next_nanobot;
            if (nanobot->object->height > 0 && nanobot->object->width > 0)
            {
                nanobot->object->height = 0;
                nanobot->object->width = 0;
                remove_nanobot(nanobot, world);
            }
            nanobot = next;
            continue;
        }

        if (nanobot->invulnerability_ticks > 0)
        {
            nanobot->invulnerability_ticks--;
        }

        float previous_y = nanobot->y;

        apply_support_motion(nanobot);
        update_nanobot_ai(nanobot, player, player2, world);

        float previous_x = nanobot->x;
        float next_x = nanobot->x + nanobot->velocity_x;
        if (!nanobot->has_seen_player && nanobot->velocity_x != 0 && would_leave_support(nanobot, world, next_x))
        {
            nanobot->move_direction *= -1;
            nanobot->velocity_x = 0;
            next_x = nanobot->x;
        }

        nanobot->x = next_x;
        world_object_t *obj = world->objects;
        while (obj)

        {
            if (obj == nanobot->object || !nanobot_intersects_object(nanobot, obj))
            {
                obj = obj->next_object;
                continue;
            }

            if (!nanobot_side_blocks(obj))
            {
                obj = obj->next_object;
                continue;
            }

            if (nanobot->velocity_x > 0)
            {
                nanobot->x = obj->x - nanobot->width;
                nanobot->velocity_x = 0;
                nanobot->move_direction = -1;
            }
            else if (nanobot->velocity_x < 0)
            {
                nanobot->x = obj->x + obj->width;
                nanobot->velocity_x = 0;
                nanobot->move_direction = 1;
            }
            obj = obj->next_object;
        }

        nanobot->velocity_y += GRAVITY;
        if (nanobot->velocity_y > MAX_FALL_SPEED)
        {
            nanobot->velocity_y = MAX_FALL_SPEED;
        }

        nanobot->on_ground = false;
        nanobot->supporting_object = NULL;
        nanobot->y += nanobot->velocity_y;
        obj = world->objects;
        while (obj)
        {
            if (obj == nanobot->object || !nanobot_intersects_object(nanobot, obj))
            {
                obj = obj->next_object;
                continue;
            }

            if (nanobot->velocity_y > 0)
            {
                if (!platform_blocks_from_above(nanobot, obj, previous_y))
                {
                    obj = obj->next_object;
                    continue;
                }

                nanobot->y = obj->y - nanobot->height;
                nanobot->velocity_y = 0;
                nanobot->on_ground = true;
                nanobot->supporting_object = obj;
                nanobot->supporting_object_id = obj->id;
                nanobot->last_support_x = obj->x;
            }
            else if (nanobot->velocity_y < 0 && obj->type != PLATFORM)
            {
                nanobot->y = obj->y + obj->height;
                nanobot->velocity_y = 0;
            }
            obj = obj->next_object;
        }

        if (!nanobot->on_ground)
        {
            nanobot->supporting_object_id = 0;
            nanobot->last_support_x = previous_x;
        }

        sync_nanobot_object_position(nanobot);
        nanobot = nanobot->next_nanobot;
    }
}

void draw_nanobots(void)
{
    nanobot_t *nanobot = nanobots;
    while (nanobot)
    {
        if (nanobot->remaining_life <= 0)
        {
            nanobot = nanobot->next_nanobot;
            continue;
        }
        if (!nanobot->sprite)
        {
            nanobot = nanobot->next_nanobot;
            continue;
        }
        sprite_t *sprite_to_draw = nanobot->sprite;
        if (nanobot->initial_life == 1)
        {
            sprite_to_draw = nanobot_sprites[0];
        }
        else if (nanobot->remaining_life <= nanobot->initial_life / 2)
        {
            sprite_to_draw = nanobot_sprites[1];
        }
        else
        {
            sprite_to_draw = nanobot_sprites[2];
        }
        if (nanobot->invulnerability_ticks > 0)
        {
            if ((nanobot->invulnerability_ticks / 5) % 2 == 0)
            {
                rdpq_set_prim_color((color_t){255, 0, 0, 128});
                rdpq_mode_combiner(RDPQ_COMBINER_TEX_FLAT);
            }
        }
        rdpq_sprite_blit(sprite_to_draw, nanobot->x, nanobot->y, NULL);
        rdpq_set_mode_standard();
        rdpq_mode_combiner(RDPQ_COMBINER_TEX);
        rdpq_mode_blender(RDPQ_BLENDER_MULTIPLY);
        rdpq_mode_alphacompare(1);
        nanobot = nanobot->next_nanobot;
    }
}

void free_nanobots(void)
{
    while (nanobots)
    {
        nanobot_t *next = nanobots->next_nanobot;
        free(nanobots);
        nanobots = next;
    }
    nanobots = NULL;
    num_nanobots = 0;
}

result_t add_nanobot(world_object_t *nanobot_obj, world_t *world)
{
    if (!nanobot_obj)
    {
        result_t result = {0};
        result.success = false;
        snprintf(result.error_message, sizeof(result.error_message), "Nanobot object is NULL");
        return result;
    }

    if (nanobot_obj->type != NANOBOT)
    {
        result_t result = {0};
        result.success = false;
        snprintf(result.error_message, sizeof(result.error_message), "Object is not a nanobot");
        return result;
    }
    world_object_t *last_object = get_last_world_object(world);
    if (last_object)
    {
        last_object->next_object = nanobot_obj;
    }
    else
    {
        world->objects = nanobot_obj;
    }

    return register_nanobot(nanobot_obj);
}

result_t remove_nanobot(nanobot_t *nanobot, world_t *world)
{
    if (!nanobot)
    {
        result_t result = {0};
        result.success = false;
        snprintf(result.error_message, sizeof(result.error_message), "Nanobot is NULL");
        return result;
    }

    if (!world)
    {
        result_t result = {0};
        result.success = false;
        snprintf(result.error_message, sizeof(result.error_message), "World is NULL");
        return result;
    }

    result_t res = remove_world_object(nanobot->object, world);
    if (!res.success)
    {
        return res;
    }
    nanobot_t *current = nanobots;
    nanobot_t *previous = NULL;
    while (current)
    {
        if (current == nanobot)
        {
            if (previous)
            {
                previous->next_nanobot = current->next_nanobot;
            }
            else
            {
                nanobots = current->next_nanobot;
            }
            free(current);
            current = NULL;
            break;
        }
        previous = current;
        current = current->next_nanobot;
    }

    num_nanobots--;
    return (result_t){.success = true};
}
