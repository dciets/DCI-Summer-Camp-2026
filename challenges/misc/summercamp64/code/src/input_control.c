#include "input_control.h"
#include "ui.h"
#include "interactive.h"

static const input_button_t KONAMI_CODE_SEQUENCE[] = {
    INPUT_BUTTON_D_UP,
    INPUT_BUTTON_D_UP,
    INPUT_BUTTON_D_DOWN,
    INPUT_BUTTON_D_DOWN,
    INPUT_BUTTON_D_LEFT,
    INPUT_BUTTON_D_RIGHT,
    INPUT_BUTTON_D_LEFT,
    INPUT_BUTTON_D_RIGHT,
    INPUT_BUTTON_B,
    INPUT_BUTTON_A,
};

static const input_button_t SECRET_SEQUENCE[] = {
    INPUT_BUTTON_D_RIGHT,
    INPUT_BUTTON_D_LEFT,
    INPUT_BUTTON_D_LEFT,
    INPUT_BUTTON_D_LEFT,
    INPUT_BUTTON_D_RIGHT,
    INPUT_BUTTON_D_LEFT,
    INPUT_BUTTON_D_LEFT,
    INPUT_BUTTON_D_LEFT,
    INPUT_BUTTON_D_RIGHT,
    INPUT_BUTTON_D_LEFT,
    INPUT_BUTTON_D_LEFT,
    INPUT_BUTTON_D_LEFT,
};
static const input_button_t FAKE_SEQUENCE[] = {
    INPUT_BUTTON_A,
    INPUT_BUTTON_A,
    INPUT_BUTTON_B,
    INPUT_BUTTON_B,
    INPUT_BUTTON_A,
    INPUT_BUTTON_A,
    INPUT_BUTTON_B,
    INPUT_BUTTON_B,
    INPUT_BUTTON_A,
    INPUT_BUTTON_B,
    INPUT_BUTTON_B,
};

static input_sequence_history_t g_input_histories[JOYPAD_PORT_COUNT];
static size_t g_konami_progress[JOYPAD_PORT_COUNT];

static bool player_has_weapon(player_index_t player_index)
{
    return player_index == PLAYER_1 ? game_state.aquired_weapon : game_state.aquired_weapon2;
}

static void unlock_player_weapon(player_index_t player_index)
{
    if (player_index == PLAYER_1)
    {
        game_state.aquired_weapon = true;
    }
    else if (player_index == PLAYER_2)
    {
        game_state.aquired_weapon2 = true;
    }
    sfx_play(SFX_UNLOCK);
}

static void handle_konami_button(player_t *player, input_button_t button)
{
    if (player_has_weapon(player->index))
    {
        g_konami_progress[player->port] = 0;
        return;
    }

    size_t previous_progress = g_konami_progress[player->port];
    size_t progress = previous_progress;
    size_t sequence_length = sizeof(KONAMI_CODE_SEQUENCE) / sizeof(KONAMI_CODE_SEQUENCE[0]);

    if (button == KONAMI_CODE_SEQUENCE[progress])
    {
        progress++;
    }
    else if (progress == 2 && button == INPUT_BUTTON_D_UP)
    {
        // Allow extra leading "up" presses while still waiting for the first "down".
        progress = 2;
    }
    else
    {
        progress = 0;
    }

    if (progress > 0)
    {
        ui_flash_sword(player->index, true);
        if (progress == sequence_length)
        {
            unlock_player_weapon(player->index);
            progress = 0;
        }
        g_konami_progress[player->port] = progress;
        return;
    }

    if (previous_progress == 0)
    {
        return;
    }

    ui_flash_sword(player->index, false);
    g_konami_progress[player->port] = (button == INPUT_BUTTON_D_UP) ? 1 : 0;
}

static void input_sequence_push(joypad_port_t port, input_button_t button)
{
    input_sequence_history_t *history = &g_input_histories[port];

    if (history->count < INPUT_SEQUENCE_MAX_LENGTH)
    {
        history->buttons[history->count++] = button;
        return;
    }

    for (size_t i = 1; i < INPUT_SEQUENCE_MAX_LENGTH; i++)
    {
        history->buttons[i - 1] = history->buttons[i];
    }
    history->buttons[INPUT_SEQUENCE_MAX_LENGTH - 1] = button;
}

void record_pressed_inputs(joypad_port_t port, joypad_buttons_t pressed)
{
    if (pressed.a)
        input_sequence_push(port, INPUT_BUTTON_A);
    if (pressed.b)
        input_sequence_push(port, INPUT_BUTTON_B);
    if (pressed.z)
        input_sequence_push(port, INPUT_BUTTON_Z);
    if (pressed.start)
        input_sequence_push(port, INPUT_BUTTON_START);
    if (pressed.d_up)
        input_sequence_push(port, INPUT_BUTTON_D_UP);
    if (pressed.d_down)
        input_sequence_push(port, INPUT_BUTTON_D_DOWN);
    if (pressed.d_left)
        input_sequence_push(port, INPUT_BUTTON_D_LEFT);
    if (pressed.d_right)
        input_sequence_push(port, INPUT_BUTTON_D_RIGHT);
    if (pressed.l)
        input_sequence_push(port, INPUT_BUTTON_L);
    if (pressed.r)
        input_sequence_push(port, INPUT_BUTTON_R);
    if (pressed.c_up)
        input_sequence_push(port, INPUT_BUTTON_C_UP);
    if (pressed.c_down)
        input_sequence_push(port, INPUT_BUTTON_C_DOWN);
    if (pressed.c_left)
        input_sequence_push(port, INPUT_BUTTON_C_LEFT);
    if (pressed.c_right)
        input_sequence_push(port, INPUT_BUTTON_C_RIGHT);
}

static void handle_pressed_buttons(player_t *player, joypad_buttons_t pressed)
{
    if (pressed.a)
        handle_konami_button(player, INPUT_BUTTON_A);
    if (pressed.b)
        handle_konami_button(player, INPUT_BUTTON_B);
    if (pressed.z)
        handle_konami_button(player, INPUT_BUTTON_Z);
    if (pressed.start)
        handle_konami_button(player, INPUT_BUTTON_START);
    if (pressed.d_up)
        handle_konami_button(player, INPUT_BUTTON_D_UP);
    if (pressed.d_down)
        handle_konami_button(player, INPUT_BUTTON_D_DOWN);
    if (pressed.d_left)
        handle_konami_button(player, INPUT_BUTTON_D_LEFT);
    if (pressed.d_right)
        handle_konami_button(player, INPUT_BUTTON_D_RIGHT);
    if (pressed.l)
        handle_konami_button(player, INPUT_BUTTON_L);
    if (pressed.r)
        handle_konami_button(player, INPUT_BUTTON_R);
    if (pressed.c_up)
        handle_konami_button(player, INPUT_BUTTON_C_UP);
    if (pressed.c_down)
        handle_konami_button(player, INPUT_BUTTON_C_DOWN);
    if (pressed.c_left)
        handle_konami_button(player, INPUT_BUTTON_C_LEFT);
    if (pressed.c_right)
        handle_konami_button(player, INPUT_BUTTON_C_RIGHT);
}

bool input_sequence_matches(joypad_port_t port, const input_button_t *sequence, size_t sequence_length)
{
    if (!sequence || sequence_length == 0 || sequence_length > INPUT_SEQUENCE_MAX_LENGTH)
    {
        return false;
    }

    input_sequence_history_t *history = &g_input_histories[port];
    if (history->count < sequence_length)
    {
        return false;
    }

    size_t start_index = history->count - sequence_length;
    for (size_t i = 0; i < sequence_length; i++)
    {
        if (history->buttons[start_index + i] != sequence[i])
        {
            return false;
        }
    }

    return true;
}

void update_player_input(player_t *player, world_t *world)
{
    (void)world;

    if (player->state != PLAYER_ALIVE)
    {
        return;
    }
    joypad_buttons_t held = joypad_get_buttons_held(player->port);
    joypad_buttons_t pressed = joypad_get_buttons_pressed(player->port);

    record_pressed_inputs(player->port, pressed);
    handle_pressed_buttons(player, pressed);

    if (pressed.z)
    {
        if (interactive_is_open())
        {
            interactive_close();
            return;
        }

        player_try_interact(player);
    }

    if (interactive_is_open())
    {
        return;
    }

    if (game_state.ticks_since_flag_printed <= 0 && input_sequence_matches(player->port, SECRET_SEQUENCE, sizeof(SECRET_SEQUENCE) / sizeof(SECRET_SEQUENCE[0])))
    {
        game_state.print_flag = true;
    }
    if (game_state.ticks_since_flag_printed <= 0 && input_sequence_matches(player->port, FAKE_SEQUENCE, sizeof(FAKE_SEQUENCE) / sizeof(FAKE_SEQUENCE[0])))
    {
        game_state.print_fake = true;
    }
    // Horizontal movement
    if (held.d_left)
    {
        player->velocity_x -= player->on_ground ? GROUND_ACCEL : AIR_ACCEL;
        if (player->velocity_x < -WALK_SPEED)
        {
            player->velocity_x = -WALK_SPEED;
        }
        player->facing_right = false;
    }
    else if (held.d_right)
    {
        player->velocity_x += player->on_ground ? GROUND_ACCEL : AIR_ACCEL;
        if (player->velocity_x > WALK_SPEED)
        {
            player->velocity_x = WALK_SPEED;
        }
        player->facing_right = true;
    }
    else
    {
        // Apply friction when no horizontal input is given
        if (player->on_ground)
        {
            if (player->velocity_x > 0)
            {
                player->velocity_x -= GROUND_FRICTION;
                if (player->velocity_x < 0)
                {
                    player->velocity_x = 0;
                }
            }
            else if (player->velocity_x < 0)
            {
                player->velocity_x += GROUND_FRICTION;
                if (player->velocity_x > 0)
                {
                    player->velocity_x = 0;
                }
            }
        }
        else
        {
            if (player->velocity_x > 0)
            {
                player->velocity_x -= AIR_FRICTION;
                if (player->velocity_x < 0)
                {
                    player->velocity_x = 0;
                }
            }
            else if (player->velocity_x < 0)
            {
                player->velocity_x += AIR_FRICTION;
                if (player->velocity_x > 0)
                {
                    player->velocity_x = 0;
                }
            }
        }
    }

    // Jumping
    if (pressed.a && (player->on_ground || player->coyote_timer > 0))
    {
        player->velocity_y = JUMP_SPEED;
        player->on_ground = false;
        player->coyote_timer = 0;
    }

    bool aquired_weapon = false;
    if (player->index == PLAYER_1)
    {
        aquired_weapon = game_state.aquired_weapon;
    }
    else if (player->index == PLAYER_2)
    {
        aquired_weapon = game_state.aquired_weapon2;
    }

    if (pressed.b && aquired_weapon && !player->attacking && player->attack_cooldown_ticks == 0)
    {
        player->attacking = true;
        player->current_attack_frame = 0;
        player->attack_ticks_since_last_frame_change = 0;
    }
}
