#include "factory.h"

factory_state_t *factory_state;
sprite_t *sprites[5];
static const int MAX_AMOUNT_OF_NANOBOTS_ON_WORLD = 30;

result_t register_factories(world_t *world)
{
    factory_state_t *current_factory = NULL;
    factory_state_t *last_factory = NULL;
    world_object_t *obj = world->objects;
    while (obj)
    {
        if (obj->type == FACTORY)
        {
            current_factory = malloc(sizeof(factory_state_t));
            if (!current_factory)
            {
                result_t result = {0};
                result.success = false;
                snprintf(result.error_message, sizeof(result.error_message), "Failed to allocate factory properties");
                return result;
            }
            if (!obj->properties)
            {
                free(current_factory);
                current_factory = NULL;
                result_t result = {0};
                result.success = false;
                snprintf(result.error_message, sizeof(result.error_message), "Factory object is missing properties");
                return result;
            }
            current_factory->object = obj;
            current_factory->props = (factory_properties_t *)obj->properties;
            current_factory->initial_health = current_factory->props->life;
            current_factory->remaining_health = current_factory->initial_health;
            current_factory->ticks_since_last_spawn = 0;
            current_factory->ticks_since_last_wave = 0;
            current_factory->spawning_wave = false;
            current_factory->ticks_before_next_spawn = 0;
            current_factory->ticks_before_next_wave = 0;
            current_factory->nanobots_spawned_in_current_wave = 0;
            current_factory->nanobots_before_end_of_wave = 0;
            current_factory->invulnerability_ticks = 0;
            
            current_factory->next_factory = NULL;

            if (!factory_state)
            {
                factory_state = current_factory;
            }
            else
            {
                last_factory->next_factory = current_factory;
            }
            last_factory = current_factory;
        }
        obj = obj->next_object;
    }

    if (!current_factory)
    {
        result_t result = {0};
        result.success = true;
        return result;
    }

    result_t res = load_factory_sprites();
    if (!res.success)
    {
        free(current_factory);
        current_factory = NULL;
        return res;
    }

    result_t result = {0};
    result.success = true;
    return result;
}

result_t load_factory_sprites()
{
    const char *factory_sprite_names[5] = {
        "factory_1",
        "factory_2",
        "factory_3",
        "factory_4",
        "mini_factory_1",
    };

    for (int i = 0; i < 5; i++)
    {
        result_t res = load_sprite(factory_sprite_names[i], &sprites[i]);
        if (!res.success)
        {
            result_t result = {0};
            result.success = false;
            snprintf(result.error_message, sizeof(result.error_message), "Failed to load factory sprite: %s", factory_sprite_names[i]);
            return result;
        }
    }
    return (result_t){.success = true};
}

void free_factory()
{
    if (factory_state)
    {
        for (int i = 0; i < 5; i++)
        {
            sprites[i] = NULL;
        }

        while (factory_state)
        {
            factory_state_t *next_factory = factory_state->next_factory;
            free(factory_state);
            factory_state = next_factory;
        }
        factory_state = NULL;
    }
}

result_t update_factories(world_t *world)
{
    if (!factory_state)
    {
        return (result_t){.success = true};
    }

    factory_state_t *current_factory = factory_state;
    while (current_factory)
    {
        result_t res = update_factory(world, current_factory);
        if (!res.success)
        {
            return res;
        }
        current_factory = current_factory->next_factory;
    }
    return (result_t){.success = true};
}

result_t update_factory(world_t *world,factory_state_t *factory)
{
    if (!factory)
    {
        return (result_t){.success = true};
    }

    if (factory->remaining_health <= 0)
    {
        if (factory->object->height > 0 && factory->object->width > 0)
        {
            factory->object->height = 0;
            factory->object->width = 0;
        }
        return (result_t){.success = true};
    }

    if (!factory->spawning_wave)
    {
        factory->ticks_since_last_wave++;
        if (factory->ticks_since_last_wave < factory->ticks_before_next_wave)
        {
            return (result_t){.success = true};
        }
        if (num_nanobots > MAX_AMOUNT_OF_NANOBOTS_ON_WORLD)
        {
            return (result_t){.success = true};
        }

        factory->spawning_wave = true;
        factory->ticks_since_last_wave = 0;
        factory->ticks_before_next_spawn = factory->props->min_ticks_between_spawns + rand() % (factory->props->max_ticks_between_spawns - factory->props->min_ticks_between_spawns + 1);
        factory->ticks_before_next_wave = factory->props->min_ticks_between_waves + rand() % (factory->props->max_ticks_between_waves - factory->props->min_ticks_between_waves + 1);
        factory->nanobots_before_end_of_wave = factory->props->min_amount_of_nanobots_per_wave + rand() % (factory->props->max_amount_of_nanobots_per_wave - factory->props->min_amount_of_nanobots_per_wave + 1);
        return (result_t){.success = true};
    }

    factory->ticks_since_last_spawn++;

    if (factory->ticks_since_last_spawn < factory->ticks_before_next_spawn)
    {
        return (result_t){.success = true};
    }

    world_object_t *nanobot_obj = malloc(sizeof(world_object_t));
    if (!nanobot_obj)
    {
        result_t result = {0};
        result.success = false;
        snprintf(result.error_message, sizeof(result.error_message), "Failed to allocate nanobot world object");
        return result;
    }
    *nanobot_obj = (world_object_t){0};
    nanobot_obj->type = NANOBOT;
    nanobot_obj->x = factory->object->x + factory->object->width / 2 - 4;
    nanobot_obj->y = factory->object->y + factory->object->height - 8;
    nanobot_obj->width = 8;
    nanobot_obj->height = 8;
    nanobot_properties_t *nanobot_props = malloc(sizeof(nanobot_properties_t));
    if (!nanobot_props)
    {
        free(nanobot_obj);
        result_t result = {0};
        result.success = false;
        snprintf(result.error_message, sizeof(result.error_message), "Failed to allocate nanobot properties");
        return result;
    }
    nanobot_props->lives = factory->props->min_nanobot_life + rand() % (factory->props->max_nanobot_life - factory->props->min_nanobot_life + 1);
    if (nanobot_props->lives > 1)
    {
        nanobot_props->move_speed = 1 + rand() % 3;
    }
    else
    {
        nanobot_props->move_speed = factory->props->min_nanobot_move_speed + rand() % (factory->props->max_nanobot_move_speed - factory->props->min_nanobot_move_speed + 1);
    }
    nanobot_obj->properties = nanobot_props;
    nanobot_obj->sprite = nanobot_props->lives > 1 ? nanobot_sprites[1] : nanobot_sprites[0];
    nanobot_obj->next_object = NULL;
    result_t spawn_result = add_nanobot(nanobot_obj, world);
    if (!spawn_result.success)
    {
        free(nanobot_props);
        free(nanobot_obj);
        result_t result = {0};
        result.success = false;
        snprintf(result.error_message, sizeof(result.error_message), spawn_result.error_message);
        return result;
    }
    factory->ticks_since_last_spawn = 0;
    factory->nanobots_spawned_in_current_wave++;
    if (factory->nanobots_spawned_in_current_wave >= factory->nanobots_before_end_of_wave)
    {
        factory->spawning_wave = false;
        factory->nanobots_spawned_in_current_wave = 0;
        factory->ticks_since_last_wave = 0;
    }
    return (result_t){.success = true};
}
void factories_draw()
{
    factory_state_t *current_factory = factory_state;
    while (current_factory)
    {
        factory_draw(current_factory);
        current_factory = current_factory->next_factory;
    }
}

void factory_draw(factory_state_t *factory)
{
    sprite_t *sprite_to_draw = NULL;
    if (!factory)
    {
        return;
    }
    if (factory->remaining_health <= 0)
    {
        return;
    }
    if (factory->object->sprite)
    {
        factory->object->sprite = NULL;
    }
    if (factory->object->height != 64 || factory->object->width != 64)
    {
        sprite_to_draw = sprites[4];
    }
    else if (factory->remaining_health >= factory->initial_health * 0.85)
    {
        sprite_to_draw = sprites[0];
    }
    else if (factory->remaining_health > factory->initial_health * 0.5)
    {
        sprite_to_draw = sprites[1];
    }
    else if (factory->remaining_health > factory->initial_health * 0.25)
    {
        sprite_to_draw = sprites[2];
    }
    else
    {
        sprite_to_draw = sprites[3];
    }
    if (factory->invulnerability_ticks > 0)
    {
        factory->invulnerability_ticks--;
        if ((factory->invulnerability_ticks / 5) % 2 == 0)
        {
            rdpq_set_prim_color((color_t){255, 0, 0, 128});
            rdpq_mode_combiner(RDPQ_COMBINER_TEX_FLAT);
        }
    }
    rdpq_sprite_blit(sprite_to_draw, factory->object->x, factory->object->y, NULL);
    rdpq_set_mode_standard();
    rdpq_mode_combiner(RDPQ_COMBINER_TEX);
    rdpq_mode_blender(RDPQ_BLENDER_MULTIPLY);
    rdpq_mode_alphacompare(1);
}
