#ifndef COMMANDS_H
#define COMMANDS_H

#include <stdint.h>
#include "global_state.h"
#include "memory.h"


command_info_t get_command_info(command_type_t command);
result_t execute_current_command();
#endif // COMMANDS_H