#include "keyboard.h"
#include "gfx.h"
#include <string.h>

keyboard_state_t keyboard_state;

static const int COLUMN_WIDTH = 20;
static const int ROW_HEIGHT = 20;
static const int ROW_SPACING = 5;
static const int COLUMN_SPACING = 5;
static const int SPACEBAR_COLUMNS = 4;
static const int KEYS_PER_ROW = 10;
static const char *ROW_0_KEYS = "0123456789";
static const char *ROW_1_KEYS = "ABCDEFGHIJ";
static const char *ROW_2_KEYS = "KLMNOPQRST";
static const char *ROW_3_1_KEYS = "UVW";
static const char *ROW_3_2_KEYS = "XYZ";
static const char DELETE_KEY = '>';
static const char ENTER_KEY = '<';
static const int KEYBOARD_START_Y = 60;
static const int KEYBOARD_KEYS_START_Y = KEYBOARD_START_Y + 2 * (ROW_HEIGHT + ROW_SPACING);
static const int KEYBOARD_WIDTH = ((KEYS_PER_ROW + 1) * COLUMN_WIDTH) + ((KEYS_PER_ROW)*COLUMN_SPACING);
static const int KEYBOARD_START_X = (320 - KEYBOARD_WIDTH) / 2;
static const float BACKDROP_OPACITY = 0.7f;

static const int LOGICAL_ROWS = 5;
static const int LOGICAL_COLUMNS = 11;

static bool is_wrapped_move(int old_value, int new_value, int max_value, int direction)
{
    if (direction < 0)
    {
        return old_value == 0 && new_value == max_value - 1;
    }
    if (direction > 0)
    {
        return old_value == max_value - 1 && new_value == 0;
    }
    return false;
}

static int movement_direction(int old_value, int new_value, int max_value)
{
    if (new_value == old_value)
    {
        return 0;
    }
    if (new_value == old_value - 1 || is_wrapped_move(old_value, new_value, max_value, -1))
    {
        return -1;
    }
    if (new_value == old_value + 1 || is_wrapped_move(old_value, new_value, max_value, 1))
    {
        return 1;
    }
    return 0;
}

static int map_column_to_history_slot(int column)
{
    if (column <= 3)
    {
        return 0;
    }
    if (column <= 7)
    {
        return 1;
    }
    return 2;
}

static int map_history_slot_to_keyboard_column(int slot)
{
    if (slot <= 0)
    {
        return 0;
    }
    if (slot == 1)
    {
        return 3;
    }
    return 7;
}

static void handle_special_cases(int *new_row, int *new_column);

static void copy_bounded_string(char *dest, size_t dest_size, const char *src)
{
    if (dest_size == 0)
    {
        return;
    }

    size_t copy_length = strnlen(src, dest_size - 1);
    memcpy(dest, src, copy_length);
    dest[copy_length] = 0;
}

static void format_box_text(char *dest, size_t dest_size, const char *src)
{
    const size_t truncated_chars = 8;

    if (dest_size == 0)
    {
        return;
    }

    if (strlen(src) <= truncated_chars)
    {
        copy_bounded_string(dest, dest_size, src);
        return;
    }

    if (dest_size <= truncated_chars + 3)
    {
        copy_bounded_string(dest, dest_size, src);
        return;
    }

    memcpy(dest, src, truncated_chars);
    memcpy(dest + truncated_chars, "...", 3);
    dest[truncated_chars + 3] = 0;
}

static void draw_key_fill(int x, int y, int width, int height)
{
    rdpq_fill_rectangle(x, y, x + width, y + height);
}

static void draw_key_outline(int x, int y, int width, int height)
{
    rdpq_fill_rectangle(x, y, x + width, y + 1);
    rdpq_fill_rectangle(x, y + height - 1, x + width, y + height);
    rdpq_fill_rectangle(x, y, x + 1, y + height);
    rdpq_fill_rectangle(x + width - 1, y, x + width, y + height);
}

static void draw_keyboard_row(int key_count, int y)
{
    for (int column = 0; column < key_count; column++)
    {
        int x = KEYBOARD_START_X + column * (COLUMN_WIDTH + COLUMN_SPACING);
        draw_key_outline(x, y, COLUMN_WIDTH, ROW_HEIGHT);
    }
}

static bool is_selected_region(int row, int column_start, int column_end)
{
    return keyboard_state.currently_selected_row == row &&
           keyboard_state.currently_selected_column >= column_start &&
           keyboard_state.currently_selected_column <= column_end;
}

static void draw_centered_key_label(int x, int y, int width, int height, const char *label, int style_id)
{
    rdpq_textparms_t parms = {
        .width = GFX_SCALE(width),
        .align = ALIGN_CENTER,
        .wrap = WRAP_NONE,
        .style_id = style_id,
    };

    int label_y = y + (height / 2) + 3;
    rdpq_text_print(&parms, FONT_AT01_0_6X, GFX_SCALE(x), GFX_SCALE(label_y), label);
}

static void draw_input_text(int x, int y, int width, int height, const char *text)
{
    rdpq_textparms_t parms = {
        .width = GFX_SCALE(width - 8),
        .align = ALIGN_LEFT,
        .wrap = WRAP_NONE,
        .style_id = 0,
    };

    int text_y = y + (height / 2) + 3;
    rdpq_text_print(&parms, FONT_AT01_0_6X, GFX_SCALE(x + 4), GFX_SCALE(text_y), text);
}

static void draw_history_text(int x, int y, int width, int height, const char *text, int style_id)
{
    char display_text[KEYBOARD_HISTORY_ENTRY_SIZE];
    format_box_text(display_text, sizeof(display_text), text);

    rdpq_textparms_t parms = {
        .width = GFX_SCALE(width - 8),
        .align = ALIGN_LEFT,
        .wrap = WRAP_NONE,
        .style_id = style_id,
    };

    int text_y = y + (height / 2) + 3;
    rdpq_text_print(&parms, FONT_AT01_0_6X, GFX_SCALE(x + 4), GFX_SCALE(text_y), display_text);
}

static void draw_keyboard_row_labels(const char *keys, int start_x, int y)
{
    char label[2] = {0};

    for (int column = 0; column < (int)strlen(keys); column++)
    {
        int x = start_x + column * (COLUMN_WIDTH + COLUMN_SPACING);
        label[0] = keys[column];
        draw_centered_key_label(x, y, COLUMN_WIDTH, ROW_HEIGHT, label, 0);
    }
}

result_t keyboard_init()
{
    memset(&keyboard_state, 0, sizeof(keyboard_state));
    return (result_t){.success = true};
}

void keyboard_draw()
{
    if (keyboard_state.currently_selected_row < 0 || keyboard_state.currently_selected_row >= LOGICAL_ROWS ||
        keyboard_state.currently_selected_column < 0 || keyboard_state.currently_selected_column >= LOGICAL_COLUMNS)
    {
        return;
    }

    int top_row_rect_width = (KEYBOARD_WIDTH - (2 * COLUMN_SPACING)) / 3;
    int keyboard_rows_start_y = KEYBOARD_KEYS_START_Y + (ROW_HEIGHT + ROW_SPACING);
    int row_2_y = keyboard_rows_start_y + 2 * (ROW_HEIGHT + ROW_SPACING);
    int row_3_y = keyboard_rows_start_y + 3 * (ROW_HEIGHT + ROW_SPACING);
    int spacebar_start_x = KEYBOARD_START_X + (strlen(ROW_3_1_KEYS) * (COLUMN_WIDTH + COLUMN_SPACING));
    int row_3_right_start_x = KEYBOARD_START_X + (strlen(ROW_3_1_KEYS) + SPACEBAR_COLUMNS) * (COLUMN_WIDTH + COLUMN_SPACING);
    int enter_delete_key_x = KEYBOARD_START_X + (KEYS_PER_ROW * (COLUMN_WIDTH + COLUMN_SPACING));

    rdpq_set_mode_standard();
    rdpq_mode_combiner(RDPQ_COMBINER_FLAT);
    rdpq_mode_blender(RDPQ_BLENDER_MULTIPLY);
    rdpq_set_prim_color(RGBA32(0, 0, 0, 255 * BACKDROP_OPACITY));
    rdpq_fill_rectangle(0, 0, GFX_BASE_WIDTH, GFX_BASE_HEIGHT);

    rdpq_set_mode_fill(RGBA32(255, 255, 255, 255));

    draw_key_outline(KEYBOARD_START_X, KEYBOARD_START_Y, KEYBOARD_WIDTH, ROW_HEIGHT);

    for (int column = 0; column < 3; column++)
    {
        int x = KEYBOARD_START_X + column * (top_row_rect_width + COLUMN_SPACING);
        if (is_selected_region(0, column, column))
        {
            draw_key_fill(x, KEYBOARD_KEYS_START_Y, top_row_rect_width, ROW_HEIGHT);
        }
        draw_key_outline(x, KEYBOARD_KEYS_START_Y, top_row_rect_width, ROW_HEIGHT);
    }

    for (int column = 0; column < (int)strlen(ROW_0_KEYS); column++)
    {
        int x = KEYBOARD_START_X + column * (COLUMN_WIDTH + COLUMN_SPACING);
        if (is_selected_region(1, column, column))
        {
            draw_key_fill(x, keyboard_rows_start_y, COLUMN_WIDTH, ROW_HEIGHT);
        }
        if (is_selected_region(2, column, column))
        {
            draw_key_fill(x, keyboard_rows_start_y + (ROW_HEIGHT + ROW_SPACING), COLUMN_WIDTH, ROW_HEIGHT);
        }
        if (is_selected_region(3, column, column))
        {
            draw_key_fill(x, row_2_y, COLUMN_WIDTH, ROW_HEIGHT);
        }
        draw_key_outline(x, keyboard_rows_start_y, COLUMN_WIDTH, ROW_HEIGHT);
        draw_key_outline(x, keyboard_rows_start_y + (ROW_HEIGHT + ROW_SPACING), COLUMN_WIDTH, ROW_HEIGHT);
        draw_key_outline(x, row_2_y, COLUMN_WIDTH, ROW_HEIGHT);
    }

    for (int column = 0; column < (int)strlen(ROW_3_1_KEYS); column++)
    {
        int x = KEYBOARD_START_X + column * (COLUMN_WIDTH + COLUMN_SPACING);
        if (is_selected_region(4, column, column))
        {
            draw_key_fill(x, row_3_y, COLUMN_WIDTH, ROW_HEIGHT);
        }
        draw_key_outline(x, row_3_y, COLUMN_WIDTH, ROW_HEIGHT);
    }

    if (is_selected_region(4, 3, 6))
    {
        draw_key_fill(spacebar_start_x, row_3_y, (COLUMN_WIDTH)*SPACEBAR_COLUMNS + (SPACEBAR_COLUMNS - 1) * COLUMN_SPACING, ROW_HEIGHT);
    }
    draw_key_outline(spacebar_start_x, row_3_y, (COLUMN_WIDTH)*SPACEBAR_COLUMNS + (SPACEBAR_COLUMNS - 1) * COLUMN_SPACING, ROW_HEIGHT);

    for (int column = 0; column < (int)strlen(ROW_3_2_KEYS); column++)
    {
        int x = row_3_right_start_x + column * (COLUMN_WIDTH + COLUMN_SPACING);
        if (is_selected_region(4, 7 + column, 7 + column))
        {
            draw_key_fill(x, row_3_y, COLUMN_WIDTH, ROW_HEIGHT);
        }
        draw_key_outline(x, row_3_y, COLUMN_WIDTH, ROW_HEIGHT);
    }

    if (is_selected_region(1, 10, 10) || is_selected_region(2, 10, 10))
    {
        draw_key_fill(enter_delete_key_x, keyboard_rows_start_y, COLUMN_WIDTH, ROW_HEIGHT * 2 + ROW_SPACING);
    }
    draw_key_outline(enter_delete_key_x, keyboard_rows_start_y, COLUMN_WIDTH, ROW_HEIGHT * 2 + ROW_SPACING);

    if (is_selected_region(3, 10, 10) || is_selected_region(4, 10, 10))
    {
        draw_key_fill(enter_delete_key_x, row_2_y, COLUMN_WIDTH, ROW_HEIGHT * 2 + ROW_SPACING);
    }
    draw_key_outline(enter_delete_key_x, row_2_y, COLUMN_WIDTH, ROW_HEIGHT * 2 + ROW_SPACING);

    rdpq_set_mode_standard();
    rdpq_mode_combiner(RDPQ_COMBINER_TEX);
    rdpq_mode_blender(RDPQ_BLENDER_MULTIPLY);
    rdpq_mode_alphacompare(1);
    draw_input_text(KEYBOARD_START_X, KEYBOARD_START_Y, KEYBOARD_WIDTH, ROW_HEIGHT, keyboard_state.current_input);

    for (int column = 0; column < KEYBOARD_HISTORY_SIZE; column++)
    {
        int x = KEYBOARD_START_X + column * (top_row_rect_width + COLUMN_SPACING);
        char *history_entry = history_get_entry(column);
        if (history_entry)
        {
            draw_history_text(x, KEYBOARD_KEYS_START_Y, top_row_rect_width, ROW_HEIGHT, history_entry, is_selected_region(0, column, column) ? 1 : 0);
        }
    }

    for (int column = 0; column < (int)strlen(ROW_0_KEYS); column++)
    {
        char label[2] = {ROW_0_KEYS[column], 0};
        int x = KEYBOARD_START_X + column * (COLUMN_WIDTH + COLUMN_SPACING);
        draw_centered_key_label(x, keyboard_rows_start_y, COLUMN_WIDTH, ROW_HEIGHT, label, is_selected_region(1, column, column) ? 1 : 0);
    }

    for (int column = 0; column < (int)strlen(ROW_1_KEYS); column++)
    {
        char label[2] = {ROW_1_KEYS[column], 0};
        int x = KEYBOARD_START_X + column * (COLUMN_WIDTH + COLUMN_SPACING);
        draw_centered_key_label(x, keyboard_rows_start_y + (ROW_HEIGHT + ROW_SPACING), COLUMN_WIDTH, ROW_HEIGHT, label, is_selected_region(2, column, column) ? 1 : 0);
    }

    for (int column = 0; column < (int)strlen(ROW_2_KEYS); column++)
    {
        char label[2] = {ROW_2_KEYS[column], 0};
        int x = KEYBOARD_START_X + column * (COLUMN_WIDTH + COLUMN_SPACING);
        draw_centered_key_label(x, row_2_y, COLUMN_WIDTH, ROW_HEIGHT, label, is_selected_region(3, column, column) ? 1 : 0);
    }

    for (int column = 0; column < (int)strlen(ROW_3_1_KEYS); column++)
    {
        char label[2] = {ROW_3_1_KEYS[column], 0};
        int x = KEYBOARD_START_X + column * (COLUMN_WIDTH + COLUMN_SPACING);
        draw_centered_key_label(x, row_3_y, COLUMN_WIDTH, ROW_HEIGHT, label, is_selected_region(4, column, column) ? 1 : 0);
    }

    for (int column = 0; column < (int)strlen(ROW_3_2_KEYS); column++)
    {
        char label[2] = {ROW_3_2_KEYS[column], 0};
        int x = row_3_right_start_x + column * (COLUMN_WIDTH + COLUMN_SPACING);
        draw_centered_key_label(x, row_3_y, COLUMN_WIDTH, ROW_HEIGHT, label, is_selected_region(4, 7 + column, 7 + column) ? 1 : 0);
    }

    draw_centered_key_label(spacebar_start_x, row_3_y, (COLUMN_WIDTH)*SPACEBAR_COLUMNS + (SPACEBAR_COLUMNS - 1) * COLUMN_SPACING, ROW_HEIGHT, "SPACE", is_selected_region(4, 3, 6) ? 1 : 0);

    char enter_label[2] = {ENTER_KEY, 0};
    char delete_label[2] = {DELETE_KEY, 0};
    draw_centered_key_label(enter_delete_key_x, keyboard_rows_start_y, COLUMN_WIDTH, ROW_HEIGHT * 2 + ROW_SPACING, enter_label, (is_selected_region(1, 10, 10) || is_selected_region(2, 10, 10)) ? 1 : 0);
    draw_centered_key_label(enter_delete_key_x, row_2_y, COLUMN_WIDTH, ROW_HEIGHT * 2 + ROW_SPACING, delete_label, (is_selected_region(3, 10, 10) || is_selected_region(4, 10, 10)) ? 1 : 0);

    gfx_printf_center(REGULAR_1X, 240 - (KEYBOARD_START_Y - 15), "ENTER NAME");
    gfx_printf_center(REGULAR_0_8X, 240 - (KEYBOARD_START_Y + 40), "PRESS START TO CONFIRM");
}

void update_position(joypad_buttons_t pressed)
{
    int x_direction = 0;
    int y_direction = 0;
    if (pressed.d_left)
    {
        x_direction += -1;
    }
    else if (pressed.d_right)
    {
        x_direction += 1;
    }
    if (pressed.d_up)
    {
        y_direction += -1;
    }
    else if (pressed.d_down)
    {
        y_direction += 1;
    }
    if (x_direction == 0 && y_direction == 0)
    {
        return;
    }
    int new_row = keyboard_state.currently_selected_row + y_direction;
    int new_column = keyboard_state.currently_selected_column + x_direction;

    if (new_row < 0)
    {
        new_row = LOGICAL_ROWS - 1;
    }
    else if (new_row >= LOGICAL_ROWS)
    {
        new_row = 0;
    }
    if (new_column < 0)
    {
        new_column = LOGICAL_COLUMNS - 1;
    }
    else if (new_column >= LOGICAL_COLUMNS)
    {
        new_column = 0;
    }
    handle_special_cases(&new_row, &new_column);
    keyboard_state.currently_selected_row = new_row;
    keyboard_state.currently_selected_column = new_column;
}

void set_player_name(player_t *player)
{
    char *entry = history_push_entry(keyboard_state.current_input);
    if (player->index == PLAYER_1)
    {
        copy_bounded_string(player_data.player_name, sizeof(player_data.player_name), entry);
    }
    else
    {
        copy_bounded_string(player_data.player2_name, sizeof(player_data.player2_name), entry);
    }
    keyboard_state.current_input[0] = 0;
    keyboard_state.keyboard_visible = false;
    keyboard_state.currently_selected_row = 0;
    keyboard_state.currently_selected_column = 0;
}

void keyboard_update(player_t *player)
{
    joypad_buttons_t pressed = joypad_get_buttons_pressed(player->port);
    update_position(pressed);

    if (pressed.start)
    {
        if (strlen(keyboard_state.current_input) == 0)
        {
            return;
        }
        set_player_name(player);
        return;
    }
    if (pressed.a)
    {
        if (keyboard_state.currently_selected_row == 0)
        {
            char *history_entry = history_get_entry(keyboard_state.currently_selected_column);
            if (history_entry)
            {
                copy_bounded_string(keyboard_state.current_input, sizeof(keyboard_state.current_input), history_entry);
            }
        }
        else
        {
            char selected_char = get_selected_key_char();
            if (selected_char)
            {
                if (selected_char == DELETE_KEY)
                {
                    remove_character_from_input();
                }
                else if (selected_char == ENTER_KEY)
                {
                    if (strlen(keyboard_state.current_input) == 0)
                    {
                        return;
                    }
                    set_player_name(player);
                    return;
                }
                else
                {
                    add_character_to_input(selected_char);
                }
            }
        }
    }
}

char *history_get_entry(int index)
{
    if (index < 0 || index >= KEYBOARD_HISTORY_SIZE)
    {
        return NULL;
    }
    char *entry = keyboard_state.history[index];
    if (entry[0] == 0)
    {
        return NULL;
    }
    return entry;
}

void handle_special_cases(int *new_row, int *new_column)
{
    int old_row = keyboard_state.currently_selected_row;
    int old_column = keyboard_state.currently_selected_column;
    int row_direction = movement_direction(old_row, *new_row, LOGICAL_ROWS);
    int column_direction = movement_direction(old_column, *new_column, LOGICAL_COLUMNS);

    if (*new_row == 0)
    {
        if (row_direction != 0)
        {
            *new_column = map_column_to_history_slot(old_column);
        }
        else if (*new_column < 0 || *new_column >= 3)
        {
            if (column_direction < 0)
            {
                *new_column = 2;
            }
            else if (column_direction > 0)
            {
                *new_column = 0;
            }
            else
            {
                *new_column = (*new_column <= 3) ? 0 : ((*new_column <= 7) ? 1 : 2);
            }
        }
        return;
    }

    if (old_row == 0 && row_direction != 0)
    {
        if (*new_row == 1 || *new_row == LOGICAL_ROWS - 1)
        {
            *new_column = map_history_slot_to_keyboard_column(old_column);
        }
    }

    if (*new_row == 2 && *new_column == LOGICAL_COLUMNS - 1)
    {
        if (old_row == 1 && old_column == LOGICAL_COLUMNS - 1 && row_direction > 0)
        {
            *new_row = 3;
        }
        else
        {
            *new_row = 1;
        }
        return;
    }

    if (*new_row == 4 && *new_column == LOGICAL_COLUMNS - 1)
    {
        if (old_row == 3 && old_column == LOGICAL_COLUMNS - 1 && row_direction > 0)
        {
            *new_row = 0;
            *new_column = 2;
        }
        else
        {
            *new_row = 3;
        }
        return;
    }

    if (*new_row == 4 && *new_column >= 3 && *new_column <= 6)
    {
        if (old_row == 4 && column_direction > 0)
        {
            *new_column = 7;
        }
        else
        {
            *new_column = 3;
        }
        return;
    }

    if (*new_row == 0)
    {
        *new_column = map_column_to_history_slot(*new_column);
        return;
    }

    if (*new_row == 4 && *new_column > 10)
    {
        *new_column = 10;
    }
}

char get_selected_key_char()
{
    int row = keyboard_state.currently_selected_row;
    int column = keyboard_state.currently_selected_column;

    if (row == 0)
    {
        return 0;
    }
    if (row == 1 && column < (int)strlen(ROW_0_KEYS))
    {
        return ROW_0_KEYS[column];
    }
    if (row == 2 && column < (int)strlen(ROW_1_KEYS))
    {
        return ROW_1_KEYS[column];
    }
    if (row == 3 && column < (int)strlen(ROW_2_KEYS))
    {
        return ROW_2_KEYS[column];
    }
    if (row == 4)
    {
        if (column >= 3 && column <= 6)
        {
            return ' ';
        }
        if (column >= 0 && column < (int)strlen(ROW_3_1_KEYS))
        {
            return ROW_3_1_KEYS[column];
        }
        if (column >= 7 && column < 7 + (int)strlen(ROW_3_2_KEYS))
        {
            return ROW_3_2_KEYS[column - 7];
        }
    }
    if (column == LOGICAL_COLUMNS - 1)
    {
        if (row == 1 || row == 2)
        {
            return DELETE_KEY;
        }
        if (row == 3 || row == 4)
        {
            return ENTER_KEY;
        }
    }
    return 0;
}

void history_clear()
{
    for (int i = 0; i < KEYBOARD_HISTORY_SIZE; i++)
    {
        keyboard_state.history[i][0] = 0;
    }
}

void remove_character_from_input()
{
    int length = strlen(keyboard_state.current_input);
    if (length > 0)
    {
        keyboard_state.current_input[length - 1] = 0;
    }
}

void add_character_to_input(char c)
{
    int length = strlen(keyboard_state.current_input);
    if (length < KEYBOARD_HISTORY_ENTRY_SIZE - 1)
    {
        keyboard_state.current_input[length] = c;
        keyboard_state.current_input[length + 1] = 0;
    }
}

char *history_push_entry(const char *entry)
{
    if (strlen(entry) == 0)
    {
        return NULL;
    }
    if (strcmp(keyboard_state.history[0], entry) == 0)
    {
        return keyboard_state.history[0];
    }
    for (int i = KEYBOARD_HISTORY_SIZE - 1; i > 0; i--)
    {
        if (strcmp(keyboard_state.history[i], entry) == 0)
        {
            for (int j = i; j > 0; j--)
            {
                copy_bounded_string(keyboard_state.history[j], sizeof(keyboard_state.history[j]), keyboard_state.history[j - 1]);
            }
            copy_bounded_string(keyboard_state.history[0], sizeof(keyboard_state.history[0]), entry);
            return keyboard_state.history[0];
        }
    }

    for (int i = KEYBOARD_HISTORY_SIZE - 1; i > 0; i--)
    {
        copy_bounded_string(keyboard_state.history[i], sizeof(keyboard_state.history[i]), keyboard_state.history[i - 1]);
    }
    copy_bounded_string(keyboard_state.history[0], sizeof(keyboard_state.history[0]), entry);
    return keyboard_state.history[0];
}
