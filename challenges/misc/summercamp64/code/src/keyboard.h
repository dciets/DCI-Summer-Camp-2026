#ifndef __SC_KEYBOARD_H
#define __SC_KEYBOARD_H

#include <libdragon.h>
#include "helper.h"
#include "player.h"
#define KEYBOARD_HISTORY_SIZE 3
#define KEYBOARD_HISTORY_ENTRY_SIZE MAX_ENTRY_SIZE
typedef struct keyboard_state_s
{
    char history[KEYBOARD_HISTORY_SIZE][KEYBOARD_HISTORY_ENTRY_SIZE + 1];
    int currently_selected_row;
    int currently_selected_column;
    char current_input[KEYBOARD_HISTORY_ENTRY_SIZE + 1];
    bool keyboard_visible;
} keyboard_state_t;

extern keyboard_state_t keyboard_state;

result_t keyboard_init();
void keyboard_update(player_t *player);
char* history_get_entry(int index);
char* history_push_entry(const char* entry);
void history_clear();
void add_character_to_input(char c);
void remove_character_from_input();
void keyboard_draw();
char get_selected_key_char();
#endif // __SC_KEYBOARD_H
