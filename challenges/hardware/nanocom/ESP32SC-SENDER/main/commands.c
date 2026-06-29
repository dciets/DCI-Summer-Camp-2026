#include "commands.h"
#include <stdio.h>

static void format_hex(const uint8_t *data, size_t len, char *buffer, size_t buffer_size)
{
    size_t offset = 0;
    for (size_t i = 0; i < len && offset + 2 < buffer_size; i++)
    {
        offset += snprintf(buffer + offset, buffer_size - offset, "%02x", data[i]);
    }
}

result_t execute_move_data()
{
    uint8_t *from_addr_ptr = REGISTER_A;
    uint8_t *to_addr_ptr = REGISTER_B;
    uint8_t *len_ptr = REGISTER_C;
    uint16_t from_addr = (from_addr_ptr[0] << 8) | from_addr_ptr[1];
    uint16_t to_addr = (to_addr_ptr[0] << 8) | to_addr_ptr[1];
    uint16_t len = (len_ptr[0] << 8) | len_ptr[1];
    ESP_LOGI(STATE_TAG, "Executing MOVE_DATA received params: from=0x%04X to=0x%04X len=%u", from_addr, to_addr, len);

    result_t from_addr_result = validate_address(from_addr, (address_type_t[]){SMALL_INTERNAL_REGISTER_ADDRESS, REGULAR_INTERNAL_REGISTER_ADDRESS, RW_MEMORY_ADDRESS, RO_MEMORY_ADDRESS}, 4);
    if (!from_addr_result.success)
    {
        return from_addr_result;
    }
    result_t to_addr_result = validate_address(to_addr, (address_type_t[]){SMALL_INTERNAL_REGISTER_ADDRESS, REGULAR_INTERNAL_REGISTER_ADDRESS, OUTPUT_REGISTER_ADDRESS, RW_MEMORY_ADDRESS}, 4);
    if (!to_addr_result.success)
    {
        return to_addr_result;
    }
    uint8_t *to_buffer = get_buffer_from_address(to_addr);
    if (to_buffer == NULL)
    {
        return (result_t){.success = false, .error_code = INVALID_MEMORY_ADDRESS};
    }
    memory_operation_request_t request = {
        .from_address = from_addr,
        .to_address = to_addr,
        .len = len,
    };
    memory_operation_request_result_t operation_result = create_memory_operation(&request);
    if (!operation_result.valid)
    {
        return operation_result.validation_result;
    }
    ESP_LOGI(STATE_TAG, "MOVE_DATA validated params: from=0x%04X to=0x%04X len=%u", from_addr, to_addr, len);
    return move_data(operation_result.mem_op);
}

result_t execute_protected_read_data()
{
    uint8_t *key_addr_ptr = REGISTER_A;
    uint8_t *to_addr_ptr = REGISTER_B;

    uint16_t key_addr = (key_addr_ptr[0] << 8) | key_addr_ptr[1];
    uint16_t to_addr = (to_addr_ptr[0] << 8) | to_addr_ptr[1];
    ESP_LOGI(STATE_TAG, "Executing PROTECTED_READ_DATA received params: key=0x%04X to=0x%04X", key_addr, to_addr);

    uint16_t from_addr = 0x1000;
    result_t key_addr_result = validate_address(key_addr, (address_type_t[]){OUTPUT_REGISTER_ADDRESS, RW_MEMORY_ADDRESS}, 2);
    if (!key_addr_result.success)
    {
        return key_addr_result;
    }

    uint16_t key_addr_offset = calculate_offset_from_address(key_addr);
    uint8_t *to_buffer = get_buffer_from_address(to_addr);
    if (to_buffer == NULL)
    {
        return (result_t){.success = false, .error_code = INVALID_MEMORY_ADDRESS};
    }


    uint8_t *key_buffer = get_buffer_from_address(key_addr);
    if (key_buffer == NULL)
    {
        return (result_t){.success = false, .error_code = INVALID_MEMORY_ADDRESS};
    }

    result_t offset_validation_result = validate_offset_and_length(key_addr_offset, sizeof(SECRET_KEY), get_address_type(key_addr));
    if (!offset_validation_result.success)
    {
        return offset_validation_result;
    }
    if (memcmp(key_buffer + key_addr_offset, SECRET_KEY, sizeof(SECRET_KEY)) != 0)
    {
        return (result_t){.success = false, .error_code = UNAUTHORIZED_READ_ATTEMPT};
    }

    memory_operation_request_t request = {
        .from_address = from_addr,
        .to_address = to_addr,
        .len = PROTECTED_RO_MEMORY_SIZE,
    };

    memory_operation_request_result_t operation_result = create_memory_operation(&request);
    if (!operation_result.valid)
    {
        return operation_result.validation_result;
    }

    ESP_LOGI(STATE_TAG, "PROTECTED_READ_DATA validated params: key=0x%04X from=0x%04X to=0x%04X len=%u", key_addr, from_addr, to_addr, PROTECTED_RO_MEMORY_SIZE);
    return move_data(operation_result.mem_op);
}

result_t execute_write_data()
{
    uint8_t *to_addr_ptr = REGISTER_A;
    uint8_t *data_addr_ptr = REGISTER_F;
    uint16_t to_addr = (to_addr_ptr[0] << 8) | to_addr_ptr[1];
    uint16_t data_addr = REGISTER_F_ADDRESS;
    char data_hex[INTERNAL_REGISTER_SIZE * 2 + 1] = {0};
    format_hex(data_addr_ptr, INTERNAL_REGISTER_SIZE, data_hex, sizeof(data_hex));
    ESP_LOGI(STATE_TAG, "Executing WRITE_DATA received params: to=0x%04X data=%s", to_addr, data_hex);

    result_t to_addr_result = validate_address(to_addr, (address_type_t[]){REGULAR_INTERNAL_REGISTER_ADDRESS, RW_MEMORY_ADDRESS}, 2);
    if (!to_addr_result.success)
    {
        ESP_LOGE(STATE_TAG, "Invalid to_addr: 0x%04X, error_code: %d", to_addr, to_addr_result.error_code);
        return to_addr_result;
    }


    uint8_t *to_buffer = get_buffer_from_address(to_addr);
    if (to_buffer == NULL)
    {
        return (result_t){.success = false, .error_code = INVALID_MEMORY_ADDRESS};
    }
    memory_operation_request_t request = {
        .from_address = data_addr,
        .to_address = to_addr,
        .len = INTERNAL_REGISTER_SIZE,
    };
    memory_operation_request_result_t operation_result = create_memory_operation(&request);
    if (!operation_result.valid)
    {
        return operation_result.validation_result;
    }
    ESP_LOGI(STATE_TAG, "WRITE_DATA validated params: to=0x%04X data=%s len=%u", to_addr, data_hex, INTERNAL_REGISTER_SIZE);
    return move_data(operation_result.mem_op);
}

static const command_info_t command_info_table[COMMAND_TYPE_COUNT] = {
    [NOP] = {.type = NOP, .param_count = 0, .params = NULL, .execute = NULL},
    [MOVE_DATA] = {.type = MOVE_DATA, .param_count = 3, .params = (register_type_t[]){SMALL_REGISTER, SMALL_REGISTER, SMALL_REGISTER}, .execute = execute_move_data},
    [PROTECTED_READ_DATA] = {.type = PROTECTED_READ_DATA, .param_count = 2, .params = (register_type_t[]){SMALL_REGISTER, SMALL_REGISTER}, .execute = execute_protected_read_data},
    [WRITE_DATA] = {.type = WRITE_DATA, .param_count = 2, .params = (register_type_t[]){SMALL_REGISTER, REGULAR_REGISTER}, .execute = execute_write_data}};

command_info_t get_command_info(command_type_t command)
{
    return command_info_table[command];
}

result_t execute_current_command()
{
    if (STATE.current_command.execute != NULL)
    {
        return STATE.current_command.execute();
    }
    ESP_LOGI(STATE_TAG, "Executing NOP received params: none");
    ESP_LOGI(STATE_TAG, "NOP validated params: none");
    return (result_t){.success = true, .error_code = 0};
}
