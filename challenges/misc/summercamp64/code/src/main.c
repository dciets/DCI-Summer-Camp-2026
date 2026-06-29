#include "main.h"

static const int FLAG_PRINT_DURATION = 150;
#ifdef PUBLIC_ROM
#define FLAG_1 "DCI{FAKE_FLAG_1}"
#define FLAG_2 "DCI{FAKE_FLAG_2}"
#define FLAG_3 "DCI{FAKE_FLAG_3}"
#define FLAG_4 "DCI{FAKE_FLAG_4}"
#else
#define FLAG_1 "DCI{U_F1NISH3D_TH3_G4ME_1E8C49A}"
#define FLAG_2 "DCI{S3CR3T_031F3AE0}"
#define FLAG_3 "DCI{T3AMWORK_1S_K3Y_3E01A0C6}"
#define FLAG_4 "DCI{TRA1T0R_9B1F32AE}"
#endif

static const input_button_t MULTIPLAYER_UNLOCK_SEQUENCE[] = {
    INPUT_BUTTON_A,
    INPUT_BUTTON_L,
    INPUT_BUTTON_B,
    INPUT_BUTTON_A,
    INPUT_BUTTON_R,
    INPUT_BUTTON_B,
    INPUT_BUTTON_B,
    INPUT_BUTTON_L,
    INPUT_BUTTON_L,
};

typedef enum
{
    SCREEN_FLASH_NONE,
    SCREEN_FLASH_SUCCESS,
    SCREEN_FLASH_ERROR,
} screen_flash_state_t;

static const uint64_t FLASH_DURATION_TICKS = 6;
static const uint64_t FLASH_FULL_OPACITY_TICKS = 3;
static size_t g_multiplayer_unlock_progress = 0;
static screen_flash_state_t g_multiplayer_unlock_flash_state = SCREEN_FLASH_NONE;
static uint64_t g_multiplayer_unlock_flash_end_tick = 0;

static void reset_multiplayer_unlock_feedback(void)
{
    g_multiplayer_unlock_progress = 0;
    g_multiplayer_unlock_flash_state = SCREEN_FLASH_NONE;
    g_multiplayer_unlock_flash_end_tick = 0;
}

static void flash_multiplayer_unlock_screen(bool success)
{
    g_multiplayer_unlock_flash_state = success ? SCREEN_FLASH_SUCCESS : SCREEN_FLASH_ERROR;
    g_multiplayer_unlock_flash_end_tick = gametimer_get_ticks() + FLASH_DURATION_TICKS;
}

static uint8_t get_multiplayer_unlock_flash_alpha(void)
{
    uint64_t now = gametimer_get_ticks();
    if (g_multiplayer_unlock_flash_end_tick <= now)
    {
        return 0;
    }

    uint64_t remaining_ticks = g_multiplayer_unlock_flash_end_tick - now;
    uint64_t fade_ticks = FLASH_DURATION_TICKS - FLASH_FULL_OPACITY_TICKS;
    if (remaining_ticks > fade_ticks)
    {
        return 255;
    }

    return (uint8_t)((255 * remaining_ticks) / fade_ticks);
}

static void draw_multiplayer_unlock_flash(void)
{
    uint8_t alpha = get_multiplayer_unlock_flash_alpha();
    if (alpha == 0 || g_multiplayer_unlock_flash_state == SCREEN_FLASH_NONE)
    {
        return;
    }

    color_t color = g_multiplayer_unlock_flash_state == SCREEN_FLASH_SUCCESS
                        ? (color_t){255, 255, 255, alpha}
                        : (color_t){255, 0, 0, alpha};

    rdpq_set_prim_color(color);
    rdpq_mode_combiner(RDPQ_COMBINER_FLAT);
    rdpq_fill_rectangle(0, 0, 320, 240);
    rdpq_mode_combiner(RDPQ_COMBINER_TEX);
}

static bool process_multiplayer_unlock_button(input_button_t button)
{
    size_t progress = g_multiplayer_unlock_progress;
    size_t sequence_length = sizeof(MULTIPLAYER_UNLOCK_SEQUENCE) / sizeof(MULTIPLAYER_UNLOCK_SEQUENCE[0]);

    if (button == MULTIPLAYER_UNLOCK_SEQUENCE[progress])
    {
        progress++;
        flash_multiplayer_unlock_screen(true);
        if (progress == sequence_length)
        {
            g_multiplayer_unlock_progress = 0;
            return true;
        }

        g_multiplayer_unlock_progress = progress;
        return false;
    }

    if (progress > 0)
    {
        flash_multiplayer_unlock_screen(false);
    }
    g_multiplayer_unlock_progress = 0;
    return false;
}

static bool process_multiplayer_unlock_inputs(joypad_buttons_t pressed)
{
    if (pressed.a && process_multiplayer_unlock_button(INPUT_BUTTON_A))
        return true;
    if (pressed.b && process_multiplayer_unlock_button(INPUT_BUTTON_B))
        return true;
    if (pressed.z && process_multiplayer_unlock_button(INPUT_BUTTON_Z))
        return true;
    if (pressed.start && process_multiplayer_unlock_button(INPUT_BUTTON_START))
        return true;
    if (pressed.d_up && process_multiplayer_unlock_button(INPUT_BUTTON_D_UP))
        return true;
    if (pressed.d_down && process_multiplayer_unlock_button(INPUT_BUTTON_D_DOWN))
        return true;
    if (pressed.d_left && process_multiplayer_unlock_button(INPUT_BUTTON_D_LEFT))
        return true;
    if (pressed.d_right && process_multiplayer_unlock_button(INPUT_BUTTON_D_RIGHT))
        return true;
    if (pressed.l && process_multiplayer_unlock_button(INPUT_BUTTON_L))
        return true;
    if (pressed.r && process_multiplayer_unlock_button(INPUT_BUTTON_R))
        return true;
    if (pressed.c_up && process_multiplayer_unlock_button(INPUT_BUTTON_C_UP))
        return true;
    if (pressed.c_down && process_multiplayer_unlock_button(INPUT_BUTTON_C_DOWN))
        return true;
    if (pressed.c_left && process_multiplayer_unlock_button(INPUT_BUTTON_C_LEFT))
        return true;
    if (pressed.c_right && process_multiplayer_unlock_button(INPUT_BUTTON_C_RIGHT))
        return true;

    return false;
}

static void debug_draw_hitboxes(void)
{
    if (!game_state.world)
    {
        return;
    }

    rdpq_set_mode_fill(RGBA32(255, 255, 0, 255));
    world_object_t *obj = game_state.world->objects;
    while (obj)
    {
        if (obj->width <= 0 || obj->height <= 0)
        {
            obj = obj->next_object;
            continue;
        }

        int x0 = obj->x;
        int y0 = obj->y;
        int x1 = obj->x + obj->width;
        int y1 = obj->y + obj->height;

        rdpq_fill_rectangle(x0, y0, x1, y0 + 1);
        rdpq_fill_rectangle(x0, y1 - 1, x1, y1);
        rdpq_fill_rectangle(x0, y0, x0 + 1, y1);
        rdpq_fill_rectangle(x1 - 1, y0, x1, y1);
        obj = obj->next_object;
    }

    rdpq_set_mode_standard();
    rdpq_mode_combiner(RDPQ_COMBINER_TEX);
    rdpq_mode_blender(RDPQ_BLENDER_MULTIPLY);
    rdpq_mode_alphacompare(1);
}

int main()
{
#ifdef DEBUG_BUILD
    debug_init(DEBUG_FEATURE_LOG_ISVIEWER);
#endif

    timer_init();
    gametimer_init();
    joypad_init();
    dfs_init(DFS_DEFAULT_LOCATION);

    gfx_init();
    sfx_init();
    keyboard_init();

    lock_on_error(interactive_init());
    lock_on_error(load_ui_sprites());
    lock_on_error(load_attacks());
    lock_on_error(load_nanobot_sprites());
    
    load_single_player_world(0);
    if (game_state.world_result.success)
    {
        music_play(MUSIC_LEVEL1);
        game_state.current_music = MUSIC_LEVEL1;
    }
    while (1)
    {
        while (!game_state.world_completed)
        {
            if (gametimer_update())
            {
                update();
                display();
            }
            audio();
        }
        display_loading_screen();
        int c = 0;
        while (c < 75)
        {
            if (gametimer_update())
            {
                // c++ reference???!!!!
                c++;
            }
            audio();
        }
        if (game_state.game_finished)
        {
            break;
        }
        game_state.current_level++;
        if (game_state.current_level == 3)
        {
            reset_multiplayer_unlock_feedback();
            while (!game_state.multiplayer_mode_unlocked)
            {
                if (gametimer_update())
                {
                    gfx_display_lock();
                    {
                        gfx_printf(REGULAR_1X, 20, 210, "You finished the game!\nCongratulations!");
                        gfx_printf_center(REGULAR_0_8X, 120, FLAG_1);
                        gfx_printf(REGULAR_1X, 20, 20, "Press start to reset!");
                        draw_multiplayer_unlock_flash();
                    }
                    rdpq_detach_show();
                    joypad_poll();
                    joypad_buttons_t pressed = joypad_get_buttons_pressed(JOYPAD_PORT_1);
                    if (pressed.start)
                    {
                        reset_game(true);
                        break;
                    }
                    record_pressed_inputs(JOYPAD_PORT_1, pressed);
                    if (process_multiplayer_unlock_inputs(pressed))
                    {
                        game_state.multiplayer_mode_unlocked = true;
                        reset_multiplayer_unlock_feedback();

                        gfx_display_lock();
                        {
                            gfx_printf(REGULAR_1X, 20, 210, "Multiplayer Mode Unlocked!");
                        }
                        rdpq_detach_show();
                        int c = 0;
                        while (c < 75)
                        {
                            if (gametimer_update())
                            {
                                // c++ reference x2???!!!!
                                c++;
                            }
                            audio();
                        }
                    }
                }
                audio();
            };

            if (game_state.multiplayer_mode_unlocked)
            {
                reset();
                load_multiplayer_world();
            }
        }
        else
        {
            reset();
            load_single_player_world(game_state.current_level);
        }
    }
    while (1)
    {
        gfx_display_lock();
        {
            gfx_printf(REGULAR_1X, 20, 210, "You finished the game!\n(for real this time)\nCongratulations!");
            gfx_printf_center(REGULAR_0_8X, 120, FLAG_3);
            gfx_printf_center(REGULAR_1X, 150, "Press START to reset!");

            joypad_poll();
            joypad_buttons_t pressed = joypad_get_buttons_pressed(JOYPAD_PORT_1);
            if (pressed.start)
            {
                reset_game(true);
                break;
            }
        }
        rdpq_detach_show();
        audio();
    }
    return 0;
}

void audio()
{
    if (audio_can_write())
    {
        short *const buf = audio_write_begin();
        mixer_poll(buf, audio_get_buffer_length());
        audio_write_end();
    }
}

void lock_on_error(result_t result)
{
    if (result.success)
    {
        return;
    }
    while (1)
    {
        gfx_display_lock();
        {
            gfx_printf(REGULAR_1X, 20, 20, result.error_message);
        }
        rdpq_detach_show();
        audio();
    }
}

void load_single_player_world(int level)
{
    const char *world_name = NULL;

    switch (level)
    {
    case 0:
        world_name = "level1";
        break;
    case 1:
        world_name = "level2";
        break;
    case 2:
        world_name = "level3";
        break;
    default:
        world_name = "level1";
        break;
    }

    load_world_result_t world_result = load_world(world_name);
    player_t *player = NULL;
    world_t *world = NULL;
    if (world_result.success)
    {
        world = world_result.world;
        player = player_init(PLAYER_1, world->player_start_x, world->player_start_y);
        result_t platform_result = register_platforms(world);
        if (!platform_result.success)
        {
            world_result.success = false;
            snprintf(world_result.error_message, sizeof(world_result.error_message), platform_result.error_message);
            goto state_init;
        }
        result_t victory_flag_result = victory_flag_init(world);
        if (!victory_flag_result.success)
        {
            world_result.success = false;
            snprintf(world_result.error_message, sizeof(world_result.error_message), victory_flag_result.error_message);
            goto state_init;
        }
        result_t nanobot_result = register_nanobots(world);
        if (!nanobot_result.success)
        {
            world_result.success = false;
            snprintf(world_result.error_message, sizeof(world_result.error_message), nanobot_result.error_message);
            goto state_init;
        }
        result_t factory_result = register_factories(world);
        if (!factory_result.success)
        {
            world_result.success = false;
            snprintf(world_result.error_message, sizeof(world_result.error_message), factory_result.error_message);
            goto state_init;
        }
        result_t interactive_result = register_interactive(world);
        if (!interactive_result.success)
        {
            world_result.success = false;
            snprintf(world_result.error_message, sizeof(world_result.error_message), interactive_result.error_message);
            goto state_init;
        }
    }
state_init:
    game_state.player = player;
    game_state.player2 = NULL;
    game_state.world = world;
    game_state.world_result = world_result;
    game_state.world_completed = false;
    game_state.traitor = false;
    game_state.current_level = level;
}

void update()
{
    if (game_state.world_result.success)
    {

        if (victory_flag_check() == get_number_of_players())
        {
            music_stop();
            game_state.current_music = NO_MUSIC;
            sfx_play(SFX_WIN);
            game_state.world_completed = true;
            if (game_state.player2 && game_state.multiplayer_mode_unlocked)
            {
                game_state.game_finished = true;
            }
            return;
        }
        joypad_poll();

        if (strlen(player_data.player_name) == 0)
        {
            keyboard_state.keyboard_visible = true;
            keyboard_update(game_state.player);
            return;
        }

        if (game_state.player2 && strlen(player_data.player2_name) == 0)
        {
            if (strlen(player_data.player2_name) == 0)
            {
                keyboard_state.keyboard_visible = true;
                keyboard_update(game_state.player2);
                return;
            }
        }

        if (game_state.waiting_for_reset || game_state.player->state == PLAYER_DEAD || (game_state.player2 && game_state.player2->state == PLAYER_DEAD))
        {
            if (!game_state.played_death_sfx)
            {
                music_stop();
                game_state.current_music = NO_MUSIC;
                sfx_play(SFX_DIE);
                game_state.played_death_sfx = true;
            }
            if (joypad_get_buttons_pressed(game_state.player->port).start)
            {
                reset_game(false);
            }
            else if (game_state.player2 && joypad_get_buttons_pressed(game_state.player2->port).start)
            {
                reset_game(false);
            }

            return;
        }
        if (game_state.current_music == NO_MUSIC)
        {
            if (game_state.multiplayer_mode_unlocked)
            {
                music_play(MUSIC_MULTIPLAYER);
                game_state.current_music = MUSIC_MULTIPLAYER;
            }
            else
            {
                switch (game_state.current_level)
                {
                case 0:
                    music_play(MUSIC_LEVEL1);
                    game_state.current_music = MUSIC_LEVEL1;
                    break;
                case 1:
                    music_play(MUSIC_LEVEL2);
                    game_state.current_music = MUSIC_LEVEL2;
                    break;
                case 2:
                    music_play(MUSIC_LEVEL3);
                    game_state.current_music = MUSIC_LEVEL3;
                    break;
                default:
                    music_play(MUSIC_LEVEL1);
                    game_state.current_music = MUSIC_LEVEL1;
                    break;
                }
            }
        }
        update_player_input(game_state.player, game_state.world);
        if (!interactive_state.current_interactive)
        {
            update_player_position(game_state.player, game_state.world);
            update_platforms(game_state.world);
            update_attacks(game_state.player, game_state.player2, game_state.world);
        }
        if (game_state.player2)
        {
            update_player_input(game_state.player2, game_state.world);
            if (!interactive_state.current_interactive)
            {

                update_player_position(game_state.player2, game_state.world);
                update_attacks(game_state.player2, game_state.player, game_state.world);
            }
        }
        if (!interactive_state.current_interactive)
        {
            update_nanobots(game_state.player, game_state.player2, game_state.world);
            update_factories(game_state.world);
            update_victory_flag_state();
        }
    }
}

void display()
{
    gfx_display_lock();
    {
        do_display();
    }
    rdpq_detach_show();
}
void display_loading_screen()
{
    gfx_display_lock();
    {
        gfx_printf(REGULAR_1X, 20, 210, "You finished the level!");
        gfx_printf(REGULAR_1X, 20, 24, "Loading...");
    }
    rdpq_detach_show();
}

void do_display()
{
    if (!game_state.world_result.success)
    {
        gfx_printf(REGULAR_0_6X, 20, 210, "%s", game_state.world_result.error_message);
        return;
    }
    if (game_state.player->state == PLAYER_DEAD || (game_state.player2 && game_state.player2->state == PLAYER_DEAD))
    {
        if (game_state.traitor)
        {
            gfx_printf_center(REGULAR_0_8X, 210, "THE NANOBOTS THANK YOU FOR \nYOUR SERVICE BUT THEY HAVE \nDECIDED TO ELIMINATE YOU ANYWAY");
            gfx_printf_center(REGULAR_0_8X, 120, FLAG_4);
            gfx_printf(REGULAR_1X, 20, 30, "Press Start to Restart");

            return;
        }
        if (game_state.ticks_left_in_glitch > 0)
        {
            game_state.ticks_left_in_glitch--;
            gfx_printf(SUMMERCAMPN64_1X, 20, 30, "YOU DIED!\nPRESS START TO RESTART");
        }
        else
        {
            if (rand() % 80 == 4)
            {
                game_state.ticks_left_in_glitch = rand() % 15;
            }
            gfx_printf(REGULAR_1X, 20, 30, "You Died!\nPress Start to restart");
        }
        return;
    }
    world_draw(game_state.world);
    factories_draw();
    draw_nanobots();
    player_draw(game_state.player);
    attack_draw(game_state.player);
    if (game_state.player2)
    {
        player_draw(game_state.player2);
        attack_draw(game_state.player2);
    }
    if (game_state.print_flag && game_state.ticks_since_flag_printed < FLAG_PRINT_DURATION)
    {
        game_state.ticks_since_flag_printed++;
        gfx_printf_center(REGULAR_0_8X, 120, FLAG_2);
    }
    if (game_state.print_fake && game_state.ticks_since_flag_printed < FLAG_PRINT_DURATION)
    {
        game_state.ticks_since_flag_printed++;
        gfx_printf_center(REGULAR_0_8X, 120, "THE FLAG WAS A LIE\n(WRONG SECRET SEQUENCE)\nWOMP WOMP");
    }
    if (game_state.ticks_since_flag_printed >= FLAG_PRINT_DURATION)
    {
        game_state.print_flag = false;
        game_state.print_fake = false;
        game_state.ticks_since_flag_printed = 0;
    }
    // gfx_printf(FONT_SIZE_1X, 10, 20, "Ticks: %llu", (unsigned long long)gametimer_get_ticks());
    ui_draw();
    interactive_draw();
    if (keyboard_state.keyboard_visible)
    {
        keyboard_draw();
    }
    // debug_draw_hitboxes();
}

void reset()
{

    if (game_state.player)
    {
        free(game_state.player);
        game_state.player = NULL;
    }

    if (game_state.player2)
    {
        free(game_state.player2);
        game_state.player2 = NULL;
    }

    if (game_state.world)
    {
        free_platforms();
        free_nanobots();
        free_victory_flag_state();
        free_factory();
        free_interactive();
        world_free(game_state.world);
        game_state.world = NULL;
    }
}

void reset_game(bool full_reload)
{
    reset();

    game_state.current_level = 0;
    game_state.waiting_for_reset = false;
    game_state.aquired_weapon = false;
    game_state.world_completed = false;
    game_state.print_flag = false;
    game_state.ticks_since_flag_printed = 0;
    game_state.game_finished = false;
    game_state.multiplayer_mode_unlocked = false;
    game_state.traitor = false;
    game_state.player2 = NULL;
    game_state.aquired_weapon2 = false;
    game_state.traitor = false;
    game_state.played_death_sfx = false;
    game_state.current_music = NO_MUSIC;
    game_state.ticks_left_in_glitch = 0;

    player_data.player_name[0] = '\0';
    player_data.player2_name[0] = '\0';

    keyboard_state.currently_selected_row = 0;
    keyboard_state.currently_selected_column = 0;
    keyboard_state.current_input[0] = '\0';
    keyboard_state.keyboard_visible = false;

    interactive_state.current_interactive = NULL;
    interactive_state.interacting_player = 0;

    ui_reset_sword_feedback();
    reset_multiplayer_unlock_feedback();

    load_single_player_world(game_state.current_level);

    if (full_reload)
    {
        history_clear();
    }
}

void load_multiplayer_world()
{

    load_world_result_t world_result = load_world("multiplayer");
    player_t *player = NULL;
    player_t *player2 = NULL;
    world_t *world = NULL;
    if (world_result.success)
    {
        world = world_result.world;
        player = player_init(PLAYER_1, world->player_start_x, world->player_start_y);
        player2 = player_init(PLAYER_2, world->player2_start_x, world->player2_start_y);
        result_t platform_result = register_platforms(world);
        if (!platform_result.success)
        {
            world_result.success = false;
            snprintf(world_result.error_message, sizeof(world_result.error_message), platform_result.error_message);
            goto state_init;
        }
        result_t victory_flag_result = victory_flag_init(world);
        if (!victory_flag_result.success)
        {
            world_result.success = false;
            snprintf(world_result.error_message, sizeof(world_result.error_message), victory_flag_result.error_message);
            goto state_init;
        }
        result_t nanobot_result = register_nanobots(world);
        if (!nanobot_result.success)
        {
            world_result.success = false;
            snprintf(world_result.error_message, sizeof(world_result.error_message), nanobot_result.error_message);
            goto state_init;
        }
        result_t factory_result = register_factories(world);
        if (!factory_result.success)
        {
            world_result.success = false;
            snprintf(world_result.error_message, sizeof(world_result.error_message), factory_result.error_message);
            goto state_init;
        }
        result_t interactive_result = register_interactive(world);
        if (!interactive_result.success)
        {
            world_result.success = false;
            snprintf(world_result.error_message, sizeof(world_result.error_message), interactive_result.error_message);
            goto state_init;
        }
    }
state_init:
    game_state.player = player;
    game_state.player2 = player2;
    game_state.world = world;
    game_state.world_result = world_result;
    game_state.world_completed = false;
    game_state.traitor = false;
}
