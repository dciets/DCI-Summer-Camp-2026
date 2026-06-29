#include "gamestate.h"

game_state_t game_state;

int get_number_of_players()
{
    return game_state.player2 ? 2 : 1;
}