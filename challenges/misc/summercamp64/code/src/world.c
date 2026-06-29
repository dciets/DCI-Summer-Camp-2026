#include "world.h"

typedef struct sprite_cache_entry_s
{
    char sprite_name[33];
    sprite_t *sprite;
} sprite_cache_entry_t;

static void free_sprite_cache(sprite_cache_entry_t *cache, int cache_count)
{
    (void)cache_count;
    free(cache);
}

void world_free(world_t *world)
{
    if (!world)
    {
        return;
    }

    for (world_object_t *obj = world->objects; obj; obj = obj->next_object)
    {
        if (obj->properties)
        {
            free(obj->properties);
        }
    }

    world_object_t *obj = world->objects;
    while (obj)
    {
        world_object_t *next_object = obj->next_object;
        free(obj);
        obj = next_object;
    }

    free(world);
}

load_world_result_t load_world(const char *world_name)
{
    load_world_result_t result = {0};
    world_t *world = NULL;
    sprite_cache_entry_t *sprite_cache = NULL;
    int sprite_cache_count = 0;
    char dfs_path[64];
    snprintf(dfs_path, sizeof(dfs_path), "worlds/%s.scworld", world_name);
    int file = dfs_open(dfs_path);

    if (file < 0)
    {
        result.success = false;
        snprintf(result.error_message, sizeof(result.error_message), "Failed to open world file: %s", dfs_path);
        return result;
    }

    if (dfs_seek(file, 0, SEEK_SET) != 0)
    {
        dfs_close(file);
        result.success = false;
        snprintf(result.error_message, sizeof(result.error_message), "Failed to seek world file: %s", dfs_path);
        return result;
    }
    int file_size = dfs_size(file);
    if (file_size < 16)
    {
        dfs_close(file);
        result.success = false;
        snprintf(result.error_message, sizeof(result.error_message), "World file too small: %s", dfs_path);
        return result;
    }
    world_file_header_t header;
    if (dfs_read(&header, sizeof(header), 1, file) != sizeof(header))
    {
        result.success = false;
        snprintf(result.error_message, sizeof(result.error_message), "Failed to read world header: %s", dfs_path);
        dfs_close(file);
        return result;
    }
    if (memcmp(header.magic, "SCWL", 4) != 0)
    {
        result.success = false;
        snprintf(result.error_message, sizeof(result.error_message), "Invalid world file magic: %s", dfs_path);
        dfs_close(file);
        return result;
    }
    if (header.num_objects < 0 || file_size < sizeof(world_file_header_t) + header.num_objects * sizeof(world_object_file_entry_t))
    {
        result.success = false;
        snprintf(result.error_message, sizeof(result.error_message), "Invalid world file object count: %lu\n or file size: %d", header.num_objects, file_size);
        dfs_close(file);
        return result;
    }

    world = malloc(sizeof(world_t));
    if (!world)
    {
        result.success = false;
        snprintf(result.error_message, sizeof(result.error_message), "Failed to allocate world: %s", dfs_path);
        dfs_close(file);
        return result;
    }

    world->objects = NULL;
    world->player_start_x = header.player_start_x;
    world->player_start_y = header.player_start_y;
    world->player2_start_x = header.player2_start_x;
    world->player2_start_y = header.player2_start_y;
    world->num_objects = header.num_objects;

    sprite_cache = calloc(NUM_DIFFERENT_SPRITES, sizeof(sprite_cache_entry_t));
    if (!sprite_cache)
    {
        result.success = false;
        snprintf(result.error_message, sizeof(result.error_message), "Failed to allocate sprite cache: %s", dfs_path);
        free(world->objects);
        free(world);
        dfs_close(file);
        return result;
    }

    world->bg_sprite = NULL;
    if (strlen(header.bg_sprite_name) > 0)
    {
        result_t bg_result = load_sprite(header.bg_sprite_name, &world->bg_sprite);
        if (!bg_result.success)
        {
            result.success = false;
            snprintf(result.error_message, sizeof(result.error_message), "Failed to load background sprite: %s", header.bg_sprite_name);
            free_sprite_cache(sprite_cache, sprite_cache_count);
            free(world->objects);
            free(world);
            dfs_close(file);
            return result;
        }
    }
    world->objects = calloc(1, sizeof(world_object_t));
    if (!world->objects)
    {
        result.success = false;
        snprintf(result.error_message, sizeof(result.error_message), "Failed to allocate world objects: %s", dfs_path);
        free_sprite_cache(sprite_cache, sprite_cache_count);
        free(world);
        dfs_close(file);
        return result;
    }
    world_object_t *obj = world->objects;
    for (int i = 0; i < header.num_objects; i++)
    {
        world_object_file_entry_t entry;
        if (dfs_read(&entry, sizeof(entry), 1, file) != sizeof(entry))
        {
            result.success = false;
            snprintf(result.error_message, sizeof(result.error_message), "Failed to read world object entry: %s", dfs_path);
            goto fail;
        }
        obj->id = entry.id;
        obj->x = entry.x;
        obj->y = entry.y;
        obj->width = entry.width;
        obj->height = entry.height;
        obj->type = entry.type;

        char sprite_name[33] = {0};
        memcpy(sprite_name, entry.sprite_name, sizeof(entry.sprite_name));

        sprite_t *sprite = NULL;
        for (int j = 0; j < sprite_cache_count; j++)
        {
            if (strcmp(sprite_cache[j].sprite_name, sprite_name) == 0)
            {
                sprite = sprite_cache[j].sprite;
                break;
            }
        }

        if (!sprite)
        {
            result_t sprite_result = load_sprite(sprite_name, &sprite);
            if (!sprite_result.success)
            {
                goto fail;
            }

            strcpy(sprite_cache[sprite_cache_count].sprite_name, sprite_name);
            sprite_cache[sprite_cache_count].sprite = sprite;
            sprite_cache_count++;
        }

        obj->sprite = sprite;
        obj->properties = NULL;

        if (has_properties_for_object_type(obj->type))
        {
            result_t res = set_properties(obj, file);
            if (!res.success)
            {
                result.success = false;
                snprintf(result.error_message, sizeof(res.error_message), res.error_message);
                goto fail;
            }
        }
        if (i < header.num_objects - 1)
        {
            obj->next_object = calloc(1, sizeof(world_object_t));
            if (!obj->next_object)
            {
                result.success = false;
                snprintf(result.error_message, sizeof(result.error_message), "Failed to allocate world object: %s", dfs_path);
                goto fail;
            }
            obj = obj->next_object;
        }
        else
        {
            obj->next_object = NULL;
        }
    }
    free(sprite_cache);
    dfs_close(file);

    result.success = true;
    result.world = world;
    return result;

fail:
    free_sprite_cache(sprite_cache, sprite_cache_count);
    world_free(world);
    dfs_close(file);
    return result;
}

void world_draw(world_t *world)
{
    if (!world)
    {
        return;
    }
    sprite_t *bg = world->bg_sprite;
    if (bg)
    {
        rdpq_sprite_blit(bg, 0, 0, NULL);
    }
    world_object_t *obj = world->objects;
    while (obj)
    {
        if (obj->type == NANOBOT)
        {
            obj = obj->next_object;
            continue;
        }
        if (obj->sprite)
        {
            rdpq_sprite_blit(obj->sprite, obj->x, obj->y, NULL);
        }
        obj = obj->next_object;
    }
}

bool has_properties_for_object_type(object_type_t type)
{
    switch (type)
    {
    case PLATFORM:
    case NANOBOT:
    case FACTORY:
    case INTERACTIVE:
        return true;
    default:
        return false;
    }
}

result_t set_properties(world_object_t *obj, int file)
{
    switch (obj->type)
    {
    case PLATFORM:
        platform_properties_t *props = malloc(sizeof(platform_properties_t));
        if (!props)
        {
            result_t result = {0};
            result.success = false;
            snprintf(result.error_message, sizeof(result.error_message), "Failed to allocate platform properties");
            return result;
        }
        if (dfs_read(props, sizeof(platform_properties_t), 1, file) != sizeof(platform_properties_t))
        {
            result_t result = {0};
            result.success = false;
            snprintf(result.error_message, sizeof(result.error_message), "Failed to read platform properties from file");
            free(props);
            return result;
        }
        obj->properties = props;
        break;
    case NANOBOT:
        nanobot_properties_t *nanobot_props = malloc(sizeof(nanobot_properties_t));
        if (!nanobot_props)
        {
            result_t result = {0};
            result.success = false;
            snprintf(result.error_message, sizeof(result.error_message), "Failed to allocate nanobot properties");
            return result;
        }
        if (dfs_read(nanobot_props, sizeof(nanobot_properties_t), 1, file) != sizeof(nanobot_properties_t))
        {
            result_t result = {0};
            result.success = false;
            snprintf(result.error_message, sizeof(result.error_message), "Failed to read nanobot properties from file");
            free(nanobot_props);
            return result;
        }
        obj->properties = nanobot_props;
        break;
    case FACTORY:
        factory_properties_t *factory_props = malloc(sizeof(factory_properties_t));
        if (!factory_props)
        {
            result_t result = {0};
            result.success = false;
            snprintf(result.error_message, sizeof(result.error_message), "Failed to allocate factory properties");
            return result;
        }
        if (dfs_read(factory_props, sizeof(factory_properties_t), 1, file) != sizeof(factory_properties_t))
        {
            result_t result = {0};
            result.success = false;
            snprintf(result.error_message, sizeof(result.error_message), "Failed to read factory properties from file");
            free(factory_props);
            return result;
        }
        obj->properties = factory_props;
        break;
    case INTERACTIVE:
        interactive_properties_t *interactive_props = malloc(sizeof(interactive_properties_t));
        if (!interactive_props)
        {
            result_t result = {0};
            result.success = false;
            snprintf(result.error_message, sizeof(result.error_message), "Failed to allocate interactive properties");
            return result;
        }
        if (dfs_read(interactive_props, sizeof(interactive_properties_t), 1, file) != sizeof(interactive_properties_t))
        {
            result_t result = {0};
            result.success = false;
            snprintf(result.error_message, sizeof(result.error_message), "Failed to read interactive properties from file");
            free(interactive_props);
            return result;
        }
        obj->properties = interactive_props;
         break;
    default:
        break;
    }
    result_t result = {0};
    result.success = true;
    return result;
}

world_object_t *get_last_world_object(world_t *world)
{
    if (!world)
    {
        return NULL;
    }

    world_object_t *obj = world->objects;
    while (obj && obj->next_object)
    {
        obj = obj->next_object;
    }

    return obj;
}

int get_unique_object_id(world_t *world)
{
    int max_id = 0;
    world_object_t *obj = world->objects;
    while (obj)
    {
        if (obj->id > max_id)
        {
            max_id = obj->id;
        }
        obj = obj->next_object;
    }
    return max_id + 1;
}

result_t remove_world_object(world_object_t *obj, world_t *world)
{
    if (!obj || !world)
    {
        result_t result = {0};
        result.success = false;
        snprintf(result.error_message, sizeof(result.error_message), "Object or world is NULL");
        return result;
    }

    world_object_t *current = world->objects;
    world_object_t *prev = NULL;
    while (current)
    {
        if (current == obj)
        {
            if (prev)
            {
                prev->next_object = current->next_object;
            }
            else
            {
                world->objects = current->next_object;
            }
            free(current);
            result_t result = {0};
            result.success = true;
            return result;
        }
        prev = current;
        current = current->next_object;
    }

    result_t result = {0};
    result.success = false;
    snprintf(result.error_message, sizeof(result.error_message), "Object not found in world");
    return result;
}
