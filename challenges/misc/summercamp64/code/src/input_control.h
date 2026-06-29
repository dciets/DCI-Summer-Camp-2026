#ifndef __SC_INPUT_CONTROL_H
#define __SC_INPUT_CONTROL_H
#include "player.h"
#include <stddef.h>
#include "gamestate.h"
#include "sfx.h"
#define INPUT_SEQUENCE_MAX_LENGTH 12

typedef enum
{
    INPUT_BUTTON_A,
    INPUT_BUTTON_B,
    INPUT_BUTTON_Z,
    INPUT_BUTTON_START,
    INPUT_BUTTON_D_UP,
    INPUT_BUTTON_D_DOWN,
    INPUT_BUTTON_D_LEFT,
    INPUT_BUTTON_D_RIGHT,
    INPUT_BUTTON_L,
    INPUT_BUTTON_R,
    INPUT_BUTTON_C_UP,
    INPUT_BUTTON_C_DOWN,
    INPUT_BUTTON_C_LEFT,
    INPUT_BUTTON_C_RIGHT,
} input_button_t;
typedef struct
{
    input_button_t buttons[INPUT_SEQUENCE_MAX_LENGTH];
    size_t count;
} input_sequence_history_t;

void update_player_input(player_t *player, world_t *world);
bool input_sequence_matches(joypad_port_t port, const input_button_t *sequence, size_t sequence_length);
void record_pressed_inputs(joypad_port_t port, joypad_buttons_t pressed);
#endif
