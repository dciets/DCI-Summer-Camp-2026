#include "memory.h"

const char *MEMORY_TAG = "esp32_memory";

const char FLAG1[] = "DCI{ee6bc962-fb68-46c2-ad0e-45}\0";
const char FLAG2[] = "DCI{9b53da43-6f2d-4fe4-81a8-b2}\0";

const uint8_t SECRET_KEY[16] = {0x23, 0x3d, 0xae, 0x99, 0xd2, 0x1f, 0x03, 0xb3, 0xcf, 0x7d, 0xec, 0x19, 0x78, 0xbb, 0x5a, 0x42};

uint8_t REGISTER_A[SMALL_INTERNAL_REGISTER_SIZE] = {0};
uint8_t REGISTER_B[SMALL_INTERNAL_REGISTER_SIZE] = {0};
uint8_t REGISTER_C[SMALL_INTERNAL_REGISTER_SIZE] = {0};
uint8_t REGISTER_D[SMALL_INTERNAL_REGISTER_SIZE] = {0};
uint8_t REGISTER_E[SMALL_INTERNAL_REGISTER_SIZE] = {0};
uint8_t REGISTER_F[INTERNAL_REGISTER_SIZE] = {0};
uint8_t REGISTER_G[INTERNAL_REGISTER_SIZE] = {0};
uint8_t RW_MEMORY[RW_MEMORY_SIZE] = {0};
uint8_t RO_MEMORY[RO_MEMORY_SIZE] = {0};
uint8_t OUT_REGISTER[OUTPUT_REGISTER_SIZE] = {0};
uint8_t REGISTER_IN[INPUT_REGISTER_SIZE] = {0};

result_t validate_address(uint16_t address, address_type_t *expected_types, size_t expected_types_len)
{
    address_type_t type = get_address_type(address);
    if (type == INVALID_ADDRESS)
    {
        return (result_t){.success = false, .error_code = INVALID_MEMORY_ADDRESS};
    }
    for (size_t i = 0; i < expected_types_len; i++)
    {
        if (type == expected_types[i])
        {
            return (result_t){.success = true, .error_code = 0};
        }
    }
    return (result_t){.success = false, .error_code = INVALID_MEMORY_ADDRESS};
}

result_t validate_offset_and_length(uint16_t offset, uint16_t len, address_type_t type)
{
    switch (type)
    {
    case SMALL_INTERNAL_REGISTER_ADDRESS:
        if (offset >= SMALL_INTERNAL_REGISTER_SIZE || len > SMALL_INTERNAL_REGISTER_SIZE - offset)
        {
            return (result_t){.success = false, .error_code = ATTEMPT_TO_OPERATE_OUT_OF_BOUNDS};
        }
        break;
    case REGULAR_INTERNAL_REGISTER_ADDRESS:
        if (offset >= INTERNAL_REGISTER_SIZE || len > INTERNAL_REGISTER_SIZE - offset)
        {
            return (result_t){.success = false, .error_code = ATTEMPT_TO_OPERATE_OUT_OF_BOUNDS};
        }
        break;
    case OUTPUT_REGISTER_ADDRESS:
        if (offset >= OUTPUT_REGISTER_SIZE || len > OUTPUT_REGISTER_SIZE - offset)
        {
            return (result_t){.success = false, .error_code = ATTEMPT_TO_OPERATE_OUT_OF_BOUNDS};
        }
        break;
    case RW_MEMORY_ADDRESS:
        if (offset >= RW_MEMORY_SIZE || len > RW_MEMORY_SIZE - offset)
        {
            return (result_t){.success = false, .error_code = ATTEMPT_TO_OPERATE_OUT_OF_BOUNDS};
        }
        break;
    case RO_MEMORY_ADDRESS:
        if (offset >= RO_MEMORY_SIZE - PROTECTED_RO_MEMORY_SIZE || len > RO_MEMORY_SIZE - PROTECTED_RO_MEMORY_SIZE - offset)
        {
            return (result_t){.success = false, .error_code = ATTEMPT_TO_OPERATE_OUT_OF_BOUNDS};
        }
        break;
    case PROTECTED_RO_MEMORY_ADDRESS:
        if (offset >= PROTECTED_RO_MEMORY_SIZE || len > PROTECTED_RO_MEMORY_SIZE - offset)
        {
            return (result_t){.success = false, .error_code = ATTEMPT_TO_OPERATE_OUT_OF_BOUNDS};
        }
        break;
    default:
        return (result_t){.success = false, .error_code = INVALID_MEMORY_ADDRESS};
    }
    return (result_t){.success = true, .error_code = 0};
}

result_t validate_memory_operation(memory_operation_request_t operation)
{
    address_type_t to_type = get_address_type(operation.to_address);
    address_type_t from_type = get_address_type(operation.from_address);
    uint16_t to_offset = calculate_offset_from_address(operation.to_address);
    uint16_t from_offset = calculate_offset_from_address(operation.from_address);

    if (to_type == INVALID_ADDRESS || from_type == INVALID_ADDRESS)
    {
        return (result_t){.success = false, .error_code = INVALID_MEMORY_ADDRESS};
    }

    if (to_type == PROTECTED_RO_MEMORY_ADDRESS || to_type == RO_MEMORY_ADDRESS)
    {
        return (result_t){.success = false, .error_code = WRITE_ATTEMPT_IN_READ_ONLY_MEMORY};
    }

    if (!STATE.write_enable)
    {
        return (result_t){.success = false, .error_code = UNAUTHORIZED_WRITE_ATTEMPT};
    }

    result_t offset_len_validation_result = validate_offset_and_length(to_offset, operation.len, to_type);
    if (!offset_len_validation_result.success)
    {
        offset_len_validation_result.error_code = ATTEMPT_TO_WRITE_OUT_OF_BOUNDS;
        return offset_len_validation_result;
    }
    offset_len_validation_result = validate_offset_and_length(from_offset, operation.len, from_type);
    if (!offset_len_validation_result.success)
    {
        offset_len_validation_result.error_code = ATTEMPT_TO_READ_OUT_OF_BOUNDS;
        return offset_len_validation_result;
    }
    return (result_t){.success = true, .error_code = 0};
}

address_type_t get_address_type(uint16_t address)
{
    if (IN_RANGE(address, RW_MEMORY_ADDRESS_START, RW_MEMORY_SIZE))
    {
        return RW_MEMORY_ADDRESS;
    }
    else if (address == PROTECTED_RO_MEMORY_ADDRESS_START)
    {
        return PROTECTED_RO_MEMORY_ADDRESS;
    }
    else if (IN_RANGE(address, RO_MEMORY_ADDRESS_START, RO_MEMORY_SIZE - PROTECTED_RO_MEMORY_SIZE))
    {
        return RO_MEMORY_ADDRESS;
    }
    else if (IN_RANGE(address, REGISTER_A_ADDRESS, SMALL_INTERNAL_REGISTER_SIZE))
    {
        return SMALL_INTERNAL_REGISTER_ADDRESS;
    }
    else if (IN_RANGE(address, REGISTER_B_ADDRESS, SMALL_INTERNAL_REGISTER_SIZE))
    {
        return SMALL_INTERNAL_REGISTER_ADDRESS;
    }
    else if (IN_RANGE(address, REGISTER_C_ADDRESS, SMALL_INTERNAL_REGISTER_SIZE))
    {
        return SMALL_INTERNAL_REGISTER_ADDRESS;
    }
    else if (IN_RANGE(address, REGISTER_D_ADDRESS, SMALL_INTERNAL_REGISTER_SIZE))
    {
        return SMALL_INTERNAL_REGISTER_ADDRESS;
    }
    else if (IN_RANGE(address, REGISTER_E_ADDRESS, SMALL_INTERNAL_REGISTER_SIZE))
    {
        return SMALL_INTERNAL_REGISTER_ADDRESS;
    }
    else if (IN_RANGE(address, REGISTER_F_ADDRESS, INTERNAL_REGISTER_SIZE))
    {
        return REGULAR_INTERNAL_REGISTER_ADDRESS;
    }
    else if (IN_RANGE(address, REGISTER_G_ADDRESS, INTERNAL_REGISTER_SIZE))
    {
        return REGULAR_INTERNAL_REGISTER_ADDRESS;
    }
    else if (IN_RANGE(address, OUT_REGISTER_ADDRESS, OUTPUT_REGISTER_SIZE))
    {
        return OUTPUT_REGISTER_ADDRESS;
    }
    return INVALID_ADDRESS;
}

uint16_t calculate_offset_from_address(uint16_t address)
{
    switch (get_address_type(address))
    {
    case RW_MEMORY_ADDRESS:
        return address;
    case PROTECTED_RO_MEMORY_ADDRESS:
        return address - PROTECTED_RO_MEMORY_ADDRESS_START;
    case RO_MEMORY_ADDRESS:
        return address - RO_MEMORY_ADDRESS_START;
    case SMALL_INTERNAL_REGISTER_ADDRESS:
        return address & 0x00FF;
    case REGULAR_INTERNAL_REGISTER_ADDRESS:
        return address & 0x00FF;
    case OUTPUT_REGISTER_ADDRESS:
        return address - OUT_REGISTER_ADDRESS;
    case INVALID_ADDRESS:
    default:
        return 0;
    }
}

uint8_t *get_buffer_from_address(uint16_t address)
{
    address_type_t type = get_address_type(address);

    switch (type)
    {
    case SMALL_INTERNAL_REGISTER_ADDRESS:
        if (IN_RANGE(address, REGISTER_A_ADDRESS, SMALL_INTERNAL_REGISTER_SIZE))
        {
            return (uint8_t *)REGISTER_A;
        }
        else if (IN_RANGE(address, REGISTER_B_ADDRESS, SMALL_INTERNAL_REGISTER_SIZE))
        {
            return (uint8_t *)REGISTER_B;
        }
        if (IN_RANGE(address, REGISTER_C_ADDRESS, SMALL_INTERNAL_REGISTER_SIZE))
        {
            return (uint8_t *)REGISTER_C;
        }
        else if (IN_RANGE(address, REGISTER_D_ADDRESS, SMALL_INTERNAL_REGISTER_SIZE))
        {
            return (uint8_t *)REGISTER_D;
        }
        else if (IN_RANGE(address, REGISTER_E_ADDRESS, SMALL_INTERNAL_REGISTER_SIZE))
        {
            return (uint8_t *)REGISTER_E;
        }
        break;
    case REGULAR_INTERNAL_REGISTER_ADDRESS:
        if (IN_RANGE(address, REGISTER_F_ADDRESS, INTERNAL_REGISTER_SIZE))
        {
            return (uint8_t *)REGISTER_F;
        }
        else if (IN_RANGE(address, REGISTER_G_ADDRESS, INTERNAL_REGISTER_SIZE))
        {
            return (uint8_t *)REGISTER_G;
        }
        break;
    case OUTPUT_REGISTER_ADDRESS:
        return (uint8_t *)OUT_REGISTER;
    case RW_MEMORY_ADDRESS:
        return (uint8_t *)RW_MEMORY;
    case RO_MEMORY_ADDRESS:
        return (uint8_t *)RO_MEMORY + PROTECTED_RO_MEMORY_SIZE;
    case PROTECTED_RO_MEMORY_ADDRESS:
        return (uint8_t *)RO_MEMORY;
    default:
        return NULL;
    }

    return NULL;
}
static void ro_encryption(uint8_t *data, size_t len, uint16_t from_offset)
{
    for (size_t i = 0; i < len; i++)
    {
        data[i] ^= RO_MEMORY[(from_offset + i) % PROTECTED_RO_MEMORY_SIZE];
    }
}
result_t move_data(memory_operation_t operation)
{
    memory_operation_request_t request = *operation.request;
    uint8_t *from_buffer = get_buffer_from_address(request.from_address);
    uint8_t *to_buffer = get_buffer_from_address(request.to_address);

    if (from_buffer == NULL || to_buffer == NULL)
    {
        ESP_LOGE(MEMORY_TAG, "Invalid memory address in move_data");
        return (result_t){.success = false, .error_code = INVALID_MEMORY_ADDRESS};
    }

    memmove(to_buffer + operation.to_offset, from_buffer + operation.from_offset, request.len);
    if (get_address_type(request.from_address) == RO_MEMORY_ADDRESS)
    {
        ro_encryption(to_buffer + operation.to_offset, request.len, operation.from_offset);
    }
    return (result_t){.success = true, .error_code = 0};
}

void init_memory()
{
    memcpy(RO_MEMORY, FLAG1, sizeof(FLAG1));
    xor(RO_MEMORY, SECRET_KEY, PROTECTED_RO_MEMORY_SIZE, sizeof(SECRET_KEY));
    esp_fill_random(RO_MEMORY + PROTECTED_RO_MEMORY_SIZE, RO_MEMORY_SIZE - PROTECTED_RO_MEMORY_SIZE);
    esp_fill_random(OUT_REGISTER, OUTPUT_REGISTER_SIZE);
    uint32_t random_offset = esp_random() % (RO_MEMORY_SIZE - PROTECTED_RO_MEMORY_SIZE - sizeof(FLAG2) + 1);
    memcpy(RO_MEMORY + PROTECTED_RO_MEMORY_SIZE + random_offset, FLAG2, sizeof(FLAG2));
}

memory_operation_request_result_t create_memory_operation(memory_operation_request_t *request)
{
    result_t validation_result = validate_memory_operation(*request);
    if (!validation_result.success)
    {
        ESP_LOGE(MEMORY_TAG, "Invalid memory operation request: from_address=0x%04X, to_address=0x%04X, len=%d", request->from_address, request->to_address, request->len);
        return (memory_operation_request_result_t){.valid = false, .validation_result = validation_result};
    }
    memory_operation_t operation = {
        .from_buffer = get_buffer_from_address(request->from_address),
        .to_buffer = get_buffer_from_address(request->to_address),
        .from_offset = calculate_offset_from_address(request->from_address),
        .to_offset = calculate_offset_from_address(request->to_address),
        .request = request,
    };
    return (memory_operation_request_result_t){.valid = true, .validation_result = validation_result, .mem_op = operation};
}
