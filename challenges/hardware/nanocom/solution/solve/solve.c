#include "solve.h"

const uint8_t key[16] = {0x23, 0x3d, 0xae, 0x99, 0xd2, 0x1f, 0x03, 0xb3, 0xcf, 0x7d, 0xec, 0x19, 0x78, 0xbb, 0x5a, 0x42};

const uint8_t flag_key[32] = {0x44, 0x43, 0x49, 0x7b, 0x65, 0x65, 0x36, 0x62, 0x63, 0x39, 0x36, 0x32, 0x2d, 0x66, 0x62, 0x36, 0x38, 0x2d, 0x34, 0x36, 0x63, 0x32, 0x2d, 0x61, 0x64, 0x30, 0x65, 0x2d, 0x34, 0x35, 0x7d, 0x00};

void solve()
{
    uint8_t data[16] = {0};
    add_write_data_command_to_queue(data, 0x0300);
    add_move_data_command_to_queue(0x0300, 0x4000, 16);
    add_move_data_command_to_queue(0x0300, 0x4010, 16);
    for (size_t i = 0; i < 11; i++)
    {
        add_nop_command_to_queue();
    }
    uint8_t key_data[16] = {0};
    memcpy(key_data, key, 16);
    add_write_data_command_to_queue(key_data, 0x0310);
    add_protected_read_command_to_queue(0x0310, 0x4000);
    // Flag 1 unlocked at that point: 44 43 49 7b 65 65 36 62 63 39 36 32 2d 66 62 36 38 2d 34 36 63 32 2d 61 64 30 65 2d 34 35 7d 00
    add_nop_command_to_queue();
    add_nop_command_to_queue();
    add_nop_command_to_queue();
    for (size_t i = 0; i < 96 / 32; i++)
    {
        add_move_data_command_to_queue(0x1020 + i * 32, 0x4000, 32);
        for (size_t i = 0; i < 5; i++)
        {
            add_nop_command_to_queue();
        }
    }
}