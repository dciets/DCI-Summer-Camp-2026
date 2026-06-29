#ifndef MEMORY_H
#define MEMORY_H

#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include "helper.h"
#include "global_state.h"
#include "state.h"
#include "crypto.h"

#define INPUT_REGISTER_SIZE 8
#define SMALL_INTERNAL_REGISTER_SIZE 2
#define INTERNAL_REGISTER_SIZE 16
#define OUTPUT_REGISTER_SIZE 32
#define RW_MEMORY_SIZE 1024
#define RO_MEMORY_SIZE 128
#define PROTECTED_RO_MEMORY_SIZE 32
#define REGISTER_A_ADDRESS 0x2000
#define REGISTER_B_ADDRESS 0x2100
#define REGISTER_C_ADDRESS 0x2200
#define REGISTER_D_ADDRESS 0x2300
#define REGISTER_E_ADDRESS 0x2400
#define REGISTER_F_ADDRESS 0x3000
#define REGISTER_G_ADDRESS 0x3100
#define OUT_REGISTER_ADDRESS 0x4000
#define RW_MEMORY_ADDRESS_START 0x0000
#define PROTECTED_RO_MEMORY_ADDRESS_START 0x1000
#define RO_MEMORY_ADDRESS_START 0x1020
#define IN_RANGE(addr, memory_addr, size) \
    (((uint32_t)(addr) - (uint32_t)(memory_addr)) < (uint32_t)(size))

extern const char *MEMORY_TAG;
typedef enum address_type_e
{
    SMALL_INTERNAL_REGISTER_ADDRESS,
    REGULAR_INTERNAL_REGISTER_ADDRESS,
    OUTPUT_REGISTER_ADDRESS,
    RW_MEMORY_ADDRESS,
    RO_MEMORY_ADDRESS,
    PROTECTED_RO_MEMORY_ADDRESS,
    INVALID_ADDRESS

} address_type_t;

typedef struct memory_operation_request_s
{
    uint16_t from_address;
    uint16_t to_address;
    uint16_t len;

} memory_operation_request_t;
typedef struct memory_operation_s
{
    uint8_t *from_buffer;
    uint8_t *to_buffer;
    uint16_t from_offset;
    uint16_t to_offset;
    memory_operation_request_t *request;

} memory_operation_t;

typedef struct memory_operation_request_result_s
{
    bool valid;
    result_t validation_result;
    memory_operation_t mem_op;
} memory_operation_request_result_t;

extern uint8_t RW_MEMORY[RW_MEMORY_SIZE];

// "Safety feature" The data is XORed with the first 32 bytes of RO_MEMORY
// before being sent to a register. Because of this, the first 32 bytes of RO_MEMORY need to be read differently
// Bytes 0-31 contains the "Encryption key" for the RO_MEMORY
// We need the Secret key (present in the documentation) to be able to read the first 32 bytes of RO_MEMORY
// The first flag is stored in the first 32 bytes of RO_MEMORY and xored with the SECRET_KEY
// Command MOVE_DATA can't be used to read bytes 0-31
// Command PROTECTED_READ_DATA needs to be used instead, which requires you to provide a valid key (which is the SECRET_KEY)
// Command PROTECTED_READ_DATA can't be used to read bytes 32-127 of RO_MEMORY, but MOVE_DATA can be used for that
// The content of RO_MEMORY is xored with the encryption key when read.
extern uint8_t RO_MEMORY[RO_MEMORY_SIZE];

// Command FLow:
// Cycle 1: Read command number from REGISTER_IN
// Cycle 2: Read upper 8 bits of parameter from REGISTER_IN into REGISTER_A
// Cycle 3: Read lower 8 bits of parameter from REGISTER_IN into REGISTER_A
// Cycle 4-N - 1: Repeat Cycle 2 and 3 for REGISTER_B, REGISTER_C, REGISTER_D, REGISTER_E as needed based on command
// Cycle N: After full command is read, execute it
extern uint8_t REGISTER_IN[INPUT_REGISTER_SIZE];

extern uint8_t REGISTER_A[SMALL_INTERNAL_REGISTER_SIZE];
extern uint8_t REGISTER_B[SMALL_INTERNAL_REGISTER_SIZE];
extern uint8_t REGISTER_C[SMALL_INTERNAL_REGISTER_SIZE];
extern uint8_t REGISTER_D[SMALL_INTERNAL_REGISTER_SIZE];
extern uint8_t REGISTER_E[SMALL_INTERNAL_REGISTER_SIZE];
extern uint8_t REGISTER_F[INTERNAL_REGISTER_SIZE];
extern uint8_t REGISTER_G[INTERNAL_REGISTER_SIZE];

static uint8_t *REGULAR_INTERNAL_REGISTERS[] = {REGISTER_F, REGISTER_G};
static uint8_t *SMALL_INTERNAL_REGISTERS[] = {REGISTER_A, REGISTER_B, REGISTER_C, REGISTER_D, REGISTER_E};

extern uint8_t OUT_REGISTER[OUTPUT_REGISTER_SIZE];
extern const uint8_t SECRET_KEY[16];
// 0x000 -> 0x 3FF: RW_MEMORY

// 0x1000: PROTECTED_RO_MEMORY
// 0x1020 -> 0x107F: RO_MEMORY

// 0x2000 -> 0x2002: REGISTER_A
// 0x2100 -> 0x2102: REGISTER_B
// 0x2200 -> 0x2202: REGISTER_C
// 0x2300 -> 0x2302: REGISTER_D
// 0x2400 -> 0x2402: REGISTER_E

// 0x3000 -> 0x300F: REGISTER_F
// 0x3100 -> 0x310F: REGISTER_G

// 0x4000 -> 0x401F: OUT_REGISTER

uint8_t *get_buffer_from_address(uint16_t address);
result_t move_data(memory_operation_t operation);
memory_operation_request_result_t create_memory_operation(memory_operation_request_t *request);
address_type_t get_address_type(uint16_t address);
void init_memory();
result_t validate_address(uint16_t address, address_type_t *expected_types, size_t expected_types_len);
uint16_t calculate_offset_from_address(uint16_t address);
result_t validate_offset_and_length(uint16_t offset, uint16_t len, address_type_t type);



#endif // MEMORY_H
