#ifndef __SC_UI_H
#define __SC_UI_H
#include <libdragon.h>
#include "helper.h"
#include "gamestate.h"
#include "player.h"

typedef struct ui_sprites_s
{
    sprite_t *empty_sword_sprite;
    sprite_t *sword_sprite;
    sprite_t *flashing_sword_sprite;
    sprite_t *wrong_flashing_sword_sprite;
    sprite_t *sword_outline_sprite;
} ui_sprites_t;

extern ui_sprites_t ui_sprites;

result_t load_ui_sprites();
void ui_draw();
void ui_flash_sword(player_index_t player_index, bool success);
void ui_reset_sword_feedback(void);

#endif // __SC_UI_H
