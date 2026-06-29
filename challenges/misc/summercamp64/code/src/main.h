#ifndef MAIN_H
#define MAIN_H

#include <libdragon.h>
#include "gfx.h"
#include "sfx.h"
#include "player.h"
#include "gametimer.h"
#include "input_control.h"
#include "world.h"
#include "platform.h"
#include "victory_flag.h"
#include "gamestate.h"
#include "ui.h"
#include "helper.h"
#include "attacks.h"
#include "nanobot.h"
#include "factory.h"
#include "keyboard.h"
#include "interactive.h"

void update(void);
void display(void);
void do_display(void);
void reset_game(bool full_reload);
void load_single_player_world(int level);
void display_loading_screen(void);
void lock_on_error(result_t result);
void reset(void);
void load_multiplayer_world(void);
void audio(void);
#endif // MAIN_H
