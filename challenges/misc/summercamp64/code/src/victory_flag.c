#include "victory_flag.h"

static const char *VICTORY_FLAG_SPRITE_NAMES[4] = {
    "victory_flag_1",
    "victory_flag_2",
    "victory_flag_3",
    "victory_flag_4",
};

victory_flag_state_t victory_flag_state;
result_t victory_flag_init(world_t *world)
{
    victory_flag_state.reached = 0;
    victory_flag_state.reached_players[0] = false;
    victory_flag_state.reached_players[1] = false;
    victory_flag_state.object = NULL;
    victory_flag_state.original_sprite = NULL;
    victory_flag_state.current_sprite_index = 0;
    victory_flag_state.ticks_since_last_frame_change = 0;

    for (int i = 0; i < 4; i++)
    {
        victory_flag_state.sprites[i] = NULL;
    }
    world_object_t *obj = world->objects;
    while (obj)
    {
        if (obj->type == VICTORY_FLAG)
        {
            victory_flag_state.object = obj;
            victory_flag_state.original_sprite = obj->sprite;
            break;
        }
        obj = obj->next_object;
    }

    if (!victory_flag_state.object)
    {
        result_t result = {0};
        result.success = false;
        snprintf(result.error_message, sizeof(result.error_message), "Victory flag object not found in world");
        return result;
    }

    return load_sprites();
}

int victory_flag_check()
{
    return victory_flag_state.reached;
}

result_t victory_flag_reach(int player_index)
{
    if (victory_flag_state.reached_players[player_index])
    {
        return (result_t){.success = true};
    }

    victory_flag_state.reached_players[player_index] = true;
    victory_flag_state.reached += 1;
    return (result_t){.success = true};
}

result_t load_sprites()
{
    for (int i = 0; i < 4; i++)
    {
        sprite_t *sprite = NULL;
        result_t sprite_result = load_sprite(VICTORY_FLAG_SPRITE_NAMES[i], &sprite);
        if (!sprite_result.success)
        {
            result_t result = {0};
            result.success = false;
            snprintf(result.error_message, sizeof(result.error_message), "Failed to load sprite: %s", VICTORY_FLAG_SPRITE_NAMES[i]);
            return result;
        }
        victory_flag_state.sprites[i] = sprite;
    }
    return (result_t){.success = true};
}

void update_victory_flag_state()
{
    if (victory_flag_state.reached == get_number_of_players())
    {
        return;
    }

    victory_flag_state.ticks_since_last_frame_change++;
    if (victory_flag_state.ticks_since_last_frame_change >= 5)
    {
        victory_flag_state.current_sprite_index = (victory_flag_state.current_sprite_index + 1) % 4;
        victory_flag_state.ticks_since_last_frame_change = 0;
    }
    victory_flag_state.object->sprite = victory_flag_state.sprites[victory_flag_state.current_sprite_index];
}

void free_victory_flag_state()
{
    if (victory_flag_state.object)
    {
        victory_flag_state.object->sprite = victory_flag_state.original_sprite;
    }

    for (int i = 0; i < 4; i++)
    {
        victory_flag_state.sprites[i] = NULL;
    }
    victory_flag_state = (victory_flag_state_t){0};
}
