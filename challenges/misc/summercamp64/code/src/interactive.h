#ifndef __SC_INTERACTIVE_H
#define __SC_INTERACTIVE_H
#include "helper.h"
#include "world.h"
#include "player.h"

typedef struct interactive_object_s
{
    world_object_t *object;
    int interactive_id;
    char **dialogue_lines;
    struct interactive_object_s *next_interactive;
} interactive_object_t;

typedef struct interactive_state_s
{
    interactive_object_t *interactive_objects;
    interactive_object_t *current_interactive;
    player_index_t interacting_player;
} interactive_state_t;

extern interactive_state_t interactive_state;

result_t register_interactive(world_t *world);
void free_interactive();
result_t interact(player_t *player, interactive_object_t *interactive_obj);
result_t interactive_init();
void interactive_draw();
void interactive_close(void);
bool interactive_is_open(void);
char **get_interactive_dialogue_lines(int interactive_id);
#endif // __SC_INTERACTIVE_H
