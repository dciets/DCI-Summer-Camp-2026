#ifndef SOLVE_H
#define SOLVE_H
#include "command_state.h"

static bool should_start_filling_crypto_data = false;
static uint8_t crypto_data[105] = {};
static size_t crypto_data_initial_index = 0;
static size_t crypto_data_index = 0;

    void
    solve();
#endif