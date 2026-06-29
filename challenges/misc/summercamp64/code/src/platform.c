#include "platform.h"

platform_t **platforms;
int num_platforms;

result_t register_platforms(world_t *world)
{
    result_t result = {0};
    world_object_t *obj = world->objects;
    while (obj)
    {
        if (obj->type == PLATFORM)
        {
            result_t res = register_platform(obj);
            if (!res.success)
            {
                result.success = false;
                snprintf(result.error_message, sizeof(res.error_message), res.error_message);
                return result;
            }
        }
        obj = obj->next_object;
    }

    result.success = true;
    return result;
}

result_t register_platform(world_object_t *obj)
{
    if (!obj || obj->type != PLATFORM)
    {
        result_t result = {0};
        result.success = false;
        snprintf(result.error_message, sizeof(result.error_message), "Object is not a platform");
        return result;
    }
    platform_properties_t *props = get_platform_properties(obj);
    if (!props)
    {
        result_t result = {0};
        result.success = false;
        snprintf(result.error_message, sizeof(result.error_message), "Platform object does not have properties");
        return result;
    }
    platform_t *platform = get_platform_by_id(props->platform_id);
    if (!platform)
    {
        platform = malloc(sizeof(platform_t));
        if (!platform)
        {
            result_t result = {0};
            result.success = false;
            snprintf(result.error_message, sizeof(result.error_message), "Failed to allocate platform");
            return result;
        }
        platform->platform_id = props->platform_id;
        platform->current_move_offset = 0;
        platform->properties = props;
        platform->objects = calloc(props->platform_size, sizeof(world_object_t *));
        if (!platform->objects)
        {
            free(platform);
            result_t result = {0};
            result.success = false;
            snprintf(result.error_message, sizeof(result.error_message), "Failed to allocate platform objects array");
            return result;
        }
        platforms = realloc(platforms, sizeof(platform_t *) * (num_platforms+1));
        if (!platforms)
        {
            free(platform);
            result_t result = {0};
            result.success = false;
            snprintf(result.error_message, sizeof(result.error_message), "Failed to allocate platforms array");
            return result;
        }
        platforms[num_platforms] = platform;
        num_platforms++;
    }
    for (int i = 0; i < props->platform_size; i++)
    {
        if (!platform->objects[i])
        {
            platform->objects[i] = obj;
            break;
        }
    }
    result_t result = {0};
    result.success = true;
    return result;
}

platform_t *get_platform_by_id(int platform_id)
{
    for (int i = 0; i < num_platforms; i++)
    {
        if (platforms[i]->platform_id == platform_id)
        {
            return platforms[i];
        }
    }
    return NULL;
}
platform_properties_t *get_platform_properties(world_object_t *obj)
{
    if (!obj || obj->type != PLATFORM || !obj->properties)
    {
        return NULL;
    }
    return (platform_properties_t *)obj->properties;
}

void update_platforms(world_t *world)
{
    (void)world;
    for (int i = 0; i < num_platforms; i++)
    {
        platform_t *platform = platforms[i];
        if (!platform->properties->is_moving)
        {
            continue;
        }

        int next_offset = platform->current_move_offset + platform->properties->move_speed;
        if (next_offset > platform->properties->move_range || next_offset < 0)
        {
            platform->properties->move_speed = -platform->properties->move_speed;
            next_offset = platform->current_move_offset + platform->properties->move_speed;
        }

        platform->current_move_offset = next_offset;
        int move_amount = platform->properties->move_speed;
        for (int j = 0; j < platform->properties->platform_size; j++)
        {
            world_object_t *obj = platform->objects[j];
            obj->x += move_amount;
        }
    }
}

void free_platforms(void)
{
    if (platforms)
    {
        for (int i = 0; i < num_platforms; i++)
        {
            free(platforms[i]->objects);
            free(platforms[i]);
        }
        free(platforms);
        platforms = NULL;
        num_platforms = 0;
    }
}

