#include "interactive.h"

interactive_state_t interactive_state;

static sprite_t *pannel_sprite;

static const int PANNEL_X = 10;
static const int PANNEL_Y = 7;
static const int PANNEL_TEXT_X = 38;
static const int PANNEL_TEXT_Y = 52;
static const float PANNEL_BACKDROP_OPACITY = 0.8f;

int counters[3] = {0};
static char **get_interactive_dialogue_lines_id_0(void)
{
    static char line_0[32];
    static char line_1[32];
    static char line_2[32];
    static char *dialogue_lines[4] = {0};
    if (!dialogue_lines[0])
    {
        snprintf(line_0, sizeof(line_0), "HELLO $PLAYER_NAME");
        snprintf(line_1, sizeof(line_1), "WELCOME TO THE");
        snprintf(line_2, sizeof(line_2), "SUMMER CAMP!");
        dialogue_lines[0] = line_0;
        dialogue_lines[1] = line_1;
        dialogue_lines[2] = line_2;
        dialogue_lines[3] = NULL;
    }

    return dialogue_lines;
}
static char **get_interactive_dialogue_lines_id_1(void)
{
    static char line_0[32];
    static char line_1[32];
    static char line_2[32];
    static char line_3[32];
    static char line_4[32];
    static char line_5[32];
    static char line_6[32];
    static char *dialogue_lines[8] = {0};
    if (!dialogue_lines[0])
    {
        snprintf(line_0, sizeof(line_0), "SOMEONE TOLD ME THAT");
        snprintf(line_1, sizeof(line_1), "THERE IS A SECRET ");
        snprintf(line_2, sizeof(line_2), "SEQUENCE IN THE GAME");
        snprintf(line_3, sizeof(line_3), "SOMEONE TOLD ME THE");
        snprintf(line_4, sizeof(line_4), "TWELFT TIMES THE CHARM");
        snprintf(line_5, sizeof(line_5), "TWELVE IS ALSO");
        snprintf(line_6, sizeof(line_6), "FOUR AND FOUR AND FOUR");
        dialogue_lines[0] = line_0;
        dialogue_lines[1] = line_1;
        dialogue_lines[2] = line_2;
        dialogue_lines[3] = line_3;
        dialogue_lines[4] = line_4;
        dialogue_lines[5] = line_5;
        dialogue_lines[6] = line_6;
        dialogue_lines[7] = NULL;
    }

    return dialogue_lines;
}

static char **get_interactive_dialogue_lines_id_2(void)
{
    static char line_0[32];
    static char *dialogue_lines[2] = {0};
    if (!dialogue_lines[0])
    {
        snprintf(line_0, sizeof(line_0), "HELLO THERE");
        dialogue_lines[0] = line_0;
        dialogue_lines[1] = NULL;
    }

    return dialogue_lines;
}

static char **get_interactive_dialogue_lines_id_3(void)
{
    static char line_0[32];
    static char line_1[32];
    static char line_2[32];
    static char line_3[32];
    static char line_4[32];
    static char line_5[32];
    static char line_6[32];
    static char *dialogue_lines[8] = {0};
    if (!dialogue_lines[0])
    {
        snprintf(line_0, sizeof(line_0), "MEOW MEOW MEOW MEOW");
        snprintf(line_1, sizeof(line_1), "MEOW MEOW MEOW MEOW");
        snprintf(line_2, sizeof(line_2), "MEOW MEOW MEOW MEOW");
        snprintf(line_3, sizeof(line_3), "MEOW MEOW MEOW MEOW");
        snprintf(line_4, sizeof(line_4), "MEOW MEOW MEOW MEOW");
        snprintf(line_5, sizeof(line_5), "MEOW MEOW MEOW MEOW");
        snprintf(line_6, sizeof(line_6), "MEOW MEOW MEOW MEOW");
        dialogue_lines[0] = line_0;
        dialogue_lines[1] = line_1;
        dialogue_lines[2] = line_2;
        dialogue_lines[3] = line_3;
        dialogue_lines[4] = line_4;
        dialogue_lines[5] = line_5;
        dialogue_lines[6] = line_6;
        dialogue_lines[7] = NULL;
    }

    return dialogue_lines;
}

static char **get_interactive_dialogue_lines_id_4(void)
{
    static char line_0[32];
    static char line_1[32];
    static char *dialogue_lines[3] = {0};
    if (!dialogue_lines[0])
    {
        snprintf(line_0, sizeof(line_0), "AABBAABBABB");
        snprintf(line_1, sizeof(line_1), "IS THAT A SECRET");
        dialogue_lines[0] = line_0;
        dialogue_lines[1] = line_1;
        dialogue_lines[2] = NULL;
    }

    return dialogue_lines;
}
static char **get_interactive_dialogue_lines_id_5(void)
{
    static char line_0[32];
    static char line_1[32];
    static char line_2[32];
    static char line_3[32];
    static char line_4[32];
    static char line_5[32];
    static char line_6[32];
    static char line_7[32];
    static char *dialogue_lines[9] = {0};
    if (!dialogue_lines[0])
    {
        snprintf(line_0, sizeof(line_0), "MY MOM ALWAYS TOLD ME");
        snprintf(line_1, sizeof(line_1), "TO LOOK BOTH WAYS ");
        snprintf(line_2, sizeof(line_2), "BEFORE CROSSING THE");
        snprintf(line_3, sizeof(line_3), "STREET");
        snprintf(line_4, sizeof(line_4), "THAT IS WHY I LOOK");
        snprintf(line_5, sizeof(line_5), "RIGHT LEFT LEFT LEFT");
        snprintf(line_6, sizeof(line_6), "RIGHT LEFT LEFT LEFT");
        snprintf(line_7, sizeof(line_7), "RIGHT LEFT LEFT LEFT");
        dialogue_lines[0] = line_0;
        dialogue_lines[1] = line_1;
        dialogue_lines[2] = line_2;
        dialogue_lines[3] = line_3;
        dialogue_lines[4] = line_4;
        dialogue_lines[5] = line_5;
        dialogue_lines[6] = line_6;
        dialogue_lines[7] = line_7;
        dialogue_lines[8] = NULL;
    }

    return dialogue_lines;
}

static char **get_interactive_dialogue_lines_id_6(void)
{
    static char line_0[32];
    static char line_1[32];
    static char line_2[32];
    static char line_3[32];
    static char line_4[32];
    static char line_5[32];
    static char line_6[32];
    static char *dialogue_lines[8] = {0};
    if (!dialogue_lines[0])
    {
        snprintf(line_0, sizeof(line_0), "%s IS A", TRAITOR_NAME);
        snprintf(line_1, sizeof(line_1), "TRAITOR");
        snprintf(line_2, sizeof(line_2), "TRAITORS DONT GET");
        snprintf(line_3, sizeof(line_3), "FLAGS");
        snprintf(line_4, sizeof(line_4), "DEATH TO THE TRAITOR");
        snprintf(line_5, sizeof(line_5), "THE EXECUTIONNER");
        snprintf(line_6, sizeof(line_6), "GETS A FLAG");
        dialogue_lines[0] = line_0;
        dialogue_lines[1] = line_1;
        dialogue_lines[2] = line_2;
        dialogue_lines[3] = line_3;
        dialogue_lines[4] = line_4;
        dialogue_lines[5] = line_5;
        dialogue_lines[6] = line_6;
        dialogue_lines[7] = NULL;
    }

    return dialogue_lines;
}
static char **get_interactive_dialogue_lines_id_7(void)
{
    static char line_0[32];
    static char *dialogue_lines[2] = {0};
    if (!dialogue_lines[0])
    {
        snprintf(line_0, sizeof(line_0), "$TRAITOR_MESSAGE");
        dialogue_lines[0] = line_0;
        dialogue_lines[1] = NULL;
    }

    return dialogue_lines;
}
static char **get_invalid_interactive_dialogue_lines(void)
{
    static char line_0[128];
    static char *dialogue_lines[2] = {0};
    if (!dialogue_lines[0])
    {
        snprintf(line_0, sizeof(line_0), "ERM HUH WUH HUH HUH WUH");
        dialogue_lines[0] = line_0;
        dialogue_lines[1] = NULL;
    }

    return dialogue_lines;
}

result_t interactive_init()
{
    interactive_state.interactive_objects = NULL;
    interactive_state.current_interactive = NULL;

    return load_sprite("pannel_zoom_1", &pannel_sprite);
}

void free_interactive()
{
    interactive_object_t *current = interactive_state.interactive_objects;
    while (current)
    {
        interactive_object_t *next = current->next_interactive;
        free(current);
        current = next;
    }
    interactive_state.interactive_objects = NULL;
    interactive_state.current_interactive = NULL;
}

result_t register_interactive(world_t *world)
{
    if (!world || !world->objects)
    {
        return (result_t){.success = true};
    }

    world_object_t *obj = world->objects;
    while (obj)
    {
        if (obj->type == INTERACTIVE)
        {
            interactive_object_t *interactive_obj = malloc(sizeof(interactive_object_t));
            if (!interactive_obj)
            {
                result_t result = {0};
                result.success = false;
                snprintf(result.error_message, sizeof(result.error_message), "Failed to allocate interactive object");
                return result;
            }
            interactive_properties_t *props = (interactive_properties_t *)obj->properties;
            interactive_obj->object = obj;
            interactive_obj->interactive_id = props->interactive_id;
            interactive_obj->dialogue_lines = get_interactive_dialogue_lines(props->interactive_id);
            interactive_obj->next_interactive = interactive_state.interactive_objects;
            interactive_state.interactive_objects = interactive_obj;
        }
        obj = obj->next_object;
    }
    return (result_t){.success = true};
}

char **get_interactive_dialogue_lines(int interactive_id)
{
    char **lines = NULL;
    switch (interactive_id)
    {
    case 0:
        lines = get_interactive_dialogue_lines_id_0();
        break;
    case 1:
        lines = get_interactive_dialogue_lines_id_1();
        break;
    case 2:
        lines = get_interactive_dialogue_lines_id_2();
        break;
    case 3:
        lines = get_interactive_dialogue_lines_id_3();
        break;
    case 4:
        lines = get_interactive_dialogue_lines_id_4();
        break;
    case 5:
        lines = get_interactive_dialogue_lines_id_5();
        break;
    case 6:
        lines = get_interactive_dialogue_lines_id_6();
        break;
    case 7:
        lines = get_interactive_dialogue_lines_id_7();
        break;
    default:
        lines = get_invalid_interactive_dialogue_lines();
        break;
    }
    return lines;
}

char *replace_player_name_placeholder(const char *line, player_index_t player_index)
{
    char *player_name = player_index == PLAYER_1 ? player_data.player_name : player_data.player2_name;
    static char buffer[128];
    const char *placeholder = "$PLAYER_NAME";
    char *placeholder_pos = strstr(line, placeholder);
    if (!placeholder_pos)
    {
        return (char *)line;
    }
    size_t prefix_len = placeholder_pos - line;
    size_t player_name_len = strlen(player_name);
    size_t suffix_len = strlen(placeholder_pos + strlen(placeholder));
    if (prefix_len + player_name_len + suffix_len >= sizeof(buffer))
    {
        return (char *)line;
    }
    memcpy(buffer, line, prefix_len);
    memcpy(buffer + prefix_len, player_name, player_name_len);
    memcpy(buffer + prefix_len + player_name_len, placeholder_pos + strlen(placeholder), suffix_len);
    buffer[prefix_len + player_name_len + suffix_len] = '\0';
    return buffer;
}
char *replace_traitor_message(const char *line, player_index_t player_index)
{
    static char buffer[128];
    const char *placeholder = "$TRAITOR_MESSAGE";
    char *placeholder_pos = strstr(line, placeholder);
    if (!placeholder_pos)
    {
        return (char *)line;
    }

    char *player_name = player_index == PLAYER_1 ? player_data.player_name : player_data.player2_name;
    if (strcmp(player_name, TRAITOR_NAME) == 0)
    {
        snprintf(buffer, sizeof(buffer), "YOU ARE A TRAITOR", player_name);
    }
    else
    {
        snprintf(buffer, sizeof(buffer), "%s IS NOT A TRAITOR", player_name);
    }
    return buffer;
}

result_t interact(player_t *player, interactive_object_t *interactive_obj)
{
    result_t result = {.success = false};

    if (!player || !interactive_obj)
    {
        snprintf(result.error_message, sizeof(result.error_message), "Invalid player or interactive object");
        return result;
    }

    char **dialogue_lines = interactive_obj->dialogue_lines;
    if (!dialogue_lines || !dialogue_lines[0])
    {
        snprintf(result.error_message, sizeof(result.error_message), "No dialogue lines for this interactive object");
        return result;
    }

    interactive_state.current_interactive = interactive_obj;
    interactive_state.interacting_player = player->index;

    result.success = true;
    return result;
}

void interactive_draw()
{
    if (!interactive_state.current_interactive)
    {
        return;
    }
    char **dialogue_lines = interactive_state.current_interactive->dialogue_lines;
    int current_interactive_id = interactive_state.current_interactive->interactive_id;
    if (!dialogue_lines || !dialogue_lines[0])
    {
        return;
    }

    rdpq_set_mode_standard();
    rdpq_mode_combiner(RDPQ_COMBINER_FLAT);
    rdpq_mode_blender(RDPQ_BLENDER_MULTIPLY);
    rdpq_set_prim_color(RGBA32(0, 0, 0, 255 * PANNEL_BACKDROP_OPACITY));
    rdpq_fill_rectangle(0, 0, GFX_BASE_WIDTH, GFX_BASE_HEIGHT);

    rdpq_set_mode_standard();
    rdpq_mode_combiner(RDPQ_COMBINER_TEX);
    rdpq_mode_blender(RDPQ_BLENDER_MULTIPLY);

    if (pannel_sprite)
    {
        rdpq_sprite_blit(pannel_sprite, PANNEL_X, PANNEL_Y, NULL);
    }

    for (int i = 0; dialogue_lines[i] != NULL; i++)
    {
        char *line_to_draw = replace_player_name_placeholder(dialogue_lines[i], interactive_state.interacting_player);
        line_to_draw = replace_traitor_message(line_to_draw, interactive_state.interacting_player);
        if (counters[i] >= 0)
        {
            gfx_printf(REGULAR_0_8X, PANNEL_TEXT_X, 240 - (PANNEL_TEXT_Y + i * 15), line_to_draw);
            counters[i]--;
        }
        else
        {
            if (rand() % 130 == 0 && current_interactive_id == 0)
            {
                counters[i] = rand() % 15 + 2;
            }
            gfx_printf(SUMMERCAMPN64_1X, PANNEL_TEXT_X, 240 - (PANNEL_TEXT_Y + i * 15), line_to_draw);
        }
    }
}

void interactive_close(void)
{
    interactive_state.current_interactive = NULL;
}

bool interactive_is_open(void)
{
    return interactive_state.current_interactive != NULL;
}
