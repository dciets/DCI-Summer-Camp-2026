#ifndef HELPER_H
#define HELPER_H

#include <stdbool.h>

#define LEN(x) (sizeof(x[0]) == 0 ? 0 : sizeof(x) / sizeof(x[0]))
#define MAX_VALUE(x) ((1 << LEN(x)) - 1)

typedef enum error_code_e
{
    WRITE_ATTEMPT_IN_READ_ONLY_MEMORY = 1,
    INVALID_MEMORY_ADDRESS = 2,
    UNAUTHORIZED_WRITE_ATTEMPT = 3,
    UNAUTHORIZED_READ_ATTEMPT = 4,
    ATTEMPT_TO_WRITE_OUT_OF_BOUNDS = 5,
    ATTEMPT_TO_READ_OUT_OF_BOUNDS = 6,
    INVALID_COMMAND = 7,
    INVALID_PARAMETER = 8,
    INTERUPTED_COMMAND = 9,
    ATTEMPT_TO_EXECUTE_COMMAND_WHEN_READING = 10,
    ATTEMPT_TO_OPERATE_OUT_OF_BOUNDS = 11,
} error_code_t;

typedef struct result_s
{
    bool success;
    error_code_t error_code;
} result_t;

#endif
