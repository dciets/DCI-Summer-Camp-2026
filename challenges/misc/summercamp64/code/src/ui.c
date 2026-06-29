#include "ui.h"
#include "gametimer.h"

typedef enum
{
    UI_FLASH_NONE,
    UI_FLASH_SUCCESS,
    UI_FLASH_ERROR,
} ui_flash_state_t;

static const char *UI_SPRITE_NAMES[5] = {
    "empty_sword_1",
    "sword_1",
    "flashing_sword_1",
    "wrong_flashing_sword_1",
    "sword_outline_1",
};

static const int SWORD_X = 284;
static const int SWORD_Y = 206;
static const int SWORD2_X = 20;
static const uint64_t UI_FLASH_DURATION_TICKS = 6;
static const uint64_t UI_FLASH_FULL_OPACITY_TICKS = 2;

ui_sprites_t ui_sprites;
static ui_flash_state_t g_sword_flash_states[2];
static uint64_t g_sword_flash_end_ticks[2];

static sprite_t *get_flash_sprite(player_index_t player_index)
{
    if (g_sword_flash_end_ticks[player_index] > gametimer_get_ticks())
    {
        if (g_sword_flash_states[player_index] == UI_FLASH_SUCCESS)
        {
            return ui_sprites.flashing_sword_sprite;
        }

        if (g_sword_flash_states[player_index] == UI_FLASH_ERROR)
        {
            return ui_sprites.wrong_flashing_sword_sprite;
        }
    }

    return ui_sprites.empty_sword_sprite;
}

static uint8_t get_flash_alpha(player_index_t player_index)
{
    uint64_t now = gametimer_get_ticks();
    uint64_t end_tick = g_sword_flash_end_ticks[player_index];
    if (end_tick <= now)
    {
        return 0;
    }

    uint64_t remaining_ticks = end_tick - now;
    uint64_t fade_ticks = UI_FLASH_DURATION_TICKS - UI_FLASH_FULL_OPACITY_TICKS;
    if (remaining_ticks > fade_ticks)
    {
        return 255;
    }

    return (uint8_t)((255 * remaining_ticks) / fade_ticks);
}

static void draw_locked_sword(player_index_t player_index, int x, bool flip_x)
{
    rdpq_blitparms_t parms = {.flip_x = flip_x};
    rdpq_sprite_blit(ui_sprites.empty_sword_sprite, x, SWORD_Y, flip_x ? &parms : NULL);

    sprite_t *flash_sprite = get_flash_sprite(player_index);
    uint8_t flash_alpha = get_flash_alpha(player_index);
    if (flash_alpha == 0 || flash_sprite == ui_sprites.empty_sword_sprite)
    {
        return;
    }

    rdpq_set_prim_color((color_t){255, 255, 255, flash_alpha});
    rdpq_mode_combiner(RDPQ_COMBINER_TEX_FLAT);
    rdpq_sprite_blit(flash_sprite, x, SWORD_Y, flip_x ? &parms : NULL);
    rdpq_mode_combiner(RDPQ_COMBINER_TEX);
}

result_t load_ui_sprites()
{
    result_t result = {0};
    result = load_sprite(UI_SPRITE_NAMES[0], &ui_sprites.empty_sword_sprite);
    if (!result.success)
    {
        result.success = false;
        snprintf(result.error_message, sizeof(result.error_message), "Failed to load sprite: %s", UI_SPRITE_NAMES[0]);
        return result;
    }
    result = load_sprite(UI_SPRITE_NAMES[1], &ui_sprites.sword_sprite);
    if (!result.success)
    {
        result.success = false;
        snprintf(result.error_message, sizeof(result.error_message), "Failed to load sprite: %s", UI_SPRITE_NAMES[1]);
        return result;
    }
    result = load_sprite(UI_SPRITE_NAMES[2], &ui_sprites.flashing_sword_sprite);
    if (!result.success)
    {
        result.success = false;
        snprintf(result.error_message, sizeof(result.error_message), "Failed to load sprite: %s", UI_SPRITE_NAMES[2]);
        return result;
    }
    result = load_sprite(UI_SPRITE_NAMES[3], &ui_sprites.wrong_flashing_sword_sprite);
    if (!result.success)
    {
        result.success = false;
        snprintf(result.error_message, sizeof(result.error_message), "Failed to load sprite: %s", UI_SPRITE_NAMES[3]);
        return result;
    }
    result = load_sprite(UI_SPRITE_NAMES[4], &ui_sprites.sword_outline_sprite);
    if (!result.success)
    {
        result.success = false;
        snprintf(result.error_message, sizeof(result.error_message), "Failed to load sprite: %s", UI_SPRITE_NAMES[4]);
        return result;
    }
    ui_reset_sword_feedback();
    result.success = true;
    return result;
}

void ui_flash_sword(player_index_t player_index, bool success)
{
    g_sword_flash_states[player_index] = success ? UI_FLASH_SUCCESS : UI_FLASH_ERROR;
    g_sword_flash_end_ticks[player_index] = gametimer_get_ticks() + UI_FLASH_DURATION_TICKS;
}

void ui_reset_sword_feedback(void)
{
    for (int i = 0; i < 2; i++)
    {
        g_sword_flash_states[i] = UI_FLASH_NONE;
        g_sword_flash_end_ticks[i] = 0;
    }
}

void ui_draw()
{
    if (!game_state.aquired_weapon)
    {
        draw_locked_sword(PLAYER_1, SWORD_X, false);
    }
    else
    {
        rdpq_sprite_blit(ui_sprites.sword_sprite, SWORD_X, SWORD_Y, NULL);
    }

    rdpq_sprite_blit(ui_sprites.sword_outline_sprite, SWORD_X - 1, SWORD_Y - 1, NULL);
    if (game_state.multiplayer_mode_unlocked)
    {
        if (!game_state.aquired_weapon2)
        {
            draw_locked_sword(PLAYER_2, SWORD2_X, true);
        }
        else
        {
            rdpq_sprite_blit(ui_sprites.sword_sprite, SWORD2_X, SWORD_Y, &(rdpq_blitparms_t){.flip_x = true});
        }

        rdpq_sprite_blit(ui_sprites.sword_outline_sprite, SWORD2_X - 1, SWORD_Y - 1, &(rdpq_blitparms_t){.flip_x = true});
    }
}
