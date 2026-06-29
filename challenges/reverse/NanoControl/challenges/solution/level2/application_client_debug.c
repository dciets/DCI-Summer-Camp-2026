#define _POSIX_C_SOURCE 200112L

#include <stdio.h>
#include <time.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <errno.h>
#include <stdbool.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>
#include <termios.h>

#define KNRM "\x1B[0m"
#define KRED "\x1B[31m"
#define KGRN "\x1B[32m"
#define KYEL "\x1B[33m"
#define KBLU "\x1B[34m"
#define KMAG "\x1B[35m"
#define KCYN "\x1B[36m"
#define KWHT "\x1B[37m"
#define KBRED "\x1B[91m"
#define KBGRN "\x1B[92m"
#define KBYEL "\x1B[93m"
#define KBBLU "\x1B[94m"
#define KBMAG "\x1B[95m"
#define KBCYN "\x1B[96m"
#define KCLEAR "\x1B[2J"
#define KHOME "\x1B[H"
#define KHIDE_CURSOR "\x1B[?25l"
#define KSHOW_CURSOR "\x1B[?25h"
#define KHIGHLIGHT "\x1B[7m"

#define SAFE_FREE(ptr) \
    ({                 \
        free(ptr);     \
        (ptr) = NULL;  \
    })

#define SAFE_MALLOC(size)                                  \
    ({                                                     \
        if (size == 0)                                     \
        {                                                  \
            error("Attempt to allocate zero bytes.");      \
        }                                                  \
        if (size > 1024 * 1024 * 100)                      \
        {                                                  \
            error("Attempt to allocate too much memory."); \
        }                                                  \
        void *ptr = malloc(size);                          \
        if (!ptr)                                          \
        {                                                  \
            error("Memory allocation failed.");            \
        }                                                  \
        ptr;                                               \
    })

#define UNBUFF_PRINTF(fmt, ...)     \
    ({                              \
        printf(fmt, ##__VA_ARGS__); \
        fflush(stdout);             \
    })

#define STDIN_FFLUSH() ({                       \
    int c;                                      \
    while ((c = getchar()) != '\n' && c != EOF) \
        ;                                       \
})

static void trim_or_drain(char *buf, size_t cap)
{
    void *newline = memchr(buf, '\n', cap);

    if (newline != NULL)
    {
        *(char *)newline = '\0';
    }
    else
    {
        STDIN_FFLUSH();
    }
}

#define MAX_HIVES 10
typedef enum nanobot_status
{
    ACTIVE,
    SLEEPING,
    DECOMMISSIONED
} nanobot_status_t;

const char *GET_GLOBAL_STATUS_QUERY = "SELECT hive_name, population FROM hives;";
typedef struct hive_s
{
    char *hive_name;
    size_t population;
} hive_t;

char *current_session_id;

typedef struct app_data_s
{
    uint32_t hives_name_sizes[MAX_HIVES];
    hive_t hives[MAX_HIVES];
    char **session_id;
    char padding[128];
} app_data_t;

uint16_t current_hive_array_state = 0;

app_data_t app_data = {
    .hives_name_sizes = {0},
    .hives = {0},
    .session_id = &current_session_id,
};

char *app_credentials = NULL;
char *superuser_password = NULL;
int sock_fd = 0;

typedef struct app_state_s
{
    int logged_in;
    char superuser_token[64];
} app_state_t;
typedef struct response_s
{
    uint32_t length;
    char *buffer;
} response_t;

void error(const char *msg);
void print_banner(void);
void debug(void);

app_state_t state;
static struct termios original_termios;
static bool raw_mode_enabled = false;
static bool interactive_ui_enabled = true;

static const char *menu_items[] = {
    "Get global NanoBot hives status",
    "Create NanoBot hive",
    "Delete NanoBot hive",
    "Edit NanoBot hive",
    "Rename NanoBot hive",
    "Display NanoBot hive information",
    "Push modifications",
    "Log in as superuser",
    "Exit",
};

#define MENU_ITEM_COUNT (sizeof(menu_items) / sizeof(menu_items[0]))

void disable_raw_mode()
{
    if (raw_mode_enabled)
    {
        tcsetattr(STDIN_FILENO, TCSAFLUSH, &original_termios);
        raw_mode_enabled = false;
    }
    UNBUFF_PRINTF(KSHOW_CURSOR);
}

void enable_raw_mode()
{
    struct termios raw;

    if (tcgetattr(STDIN_FILENO, &original_termios) == -1)
    {
        error("Failed to read terminal settings.");
    }
    atexit(disable_raw_mode);

    raw = original_termios;
    raw.c_lflag &= ~(ECHO | ICANON);
    raw.c_cc[VMIN] = 1;
    raw.c_cc[VTIME] = 0;

    if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw) == -1)
    {
        error("Failed to update terminal settings.");
    }
    raw_mode_enabled = true;
    UNBUFF_PRINTF(KHIDE_CURSOR);
}

void print_menu(size_t selected)
{
    UNBUFF_PRINTF(KCLEAR KHOME);
    UNBUFF_PRINTF("\n\n");
    print_banner();
    UNBUFF_PRINTF("Use arrow keys or j/k to choose an action. Press Enter to select.\n\n");

    for (size_t i = 0; i < MENU_ITEM_COUNT; i++)
    {
        if (i == selected)
        {
            UNBUFF_PRINTF("%s> %s%s\n", KHIGHLIGHT, menu_items[i], KNRM);
        }
        else
        {
            UNBUFF_PRINTF("  %s\n", menu_items[i]);
        }
    }
}

void print_classic_menu()
{
    UNBUFF_PRINTF("Commands:\n");
    for (size_t i = 0; i < MENU_ITEM_COUNT; i++)
    {
        UNBUFF_PRINTF("%zu. %s\n", i, menu_items[i]);
    }
    UNBUFF_PRINTF("Enter command: ");
}

void _log_message(const char *message, int severity)
{
    const char *severity_color = KNRM;
    switch (severity)
    {
    case 0:
        severity_color = KGRN;
        break;
    case 1:
        severity_color = KYEL;
        break;
    case 2:
        severity_color = KRED;
        break;
    default:
        severity_color = KNRM;
        break;
    }
    time_t now = time(NULL);
    char *timestamp = ctime(&now);
    timestamp[strcspn(timestamp, "\n")] = '\0';
    UNBUFF_PRINTF("[%s%s%s]%s %s%s\n", KBLU, timestamp, KNRM, severity_color, message, KNRM);
}
void log_message(const char *message)
{
    _log_message(message, -1);
}
void success_log(const char *message)
{
    _log_message(message, 0);
}
void warning_log(const char *message)
{
    _log_message(message, 1);
}

void error_log(const char *message)
{
    _log_message(message, 2);
}
void error(const char *msg)
{
    _log_message(msg, 2);
    if (sock_fd > 0)
    {
        close(sock_fd);
    }
    exit(EXIT_FAILURE);
}

ssize_t recv_all(int fd, void *buffer, size_t length)
{
    size_t total_received = 0;
    char *write_ptr = buffer;

    while (total_received < length)
    {
        ssize_t recv_bytes = recv(
            fd,
            write_ptr + total_received,
            length - total_received,
            0);
        if (recv_bytes < 0 && errno == EINTR)
        {
            continue;
        }
        if (recv_bytes <= 0)
        {
            return recv_bytes;
        }
        total_received += (size_t)recv_bytes;
    }

    return (ssize_t)total_received;
}

response_t send_cmd(const char *cmd)
{
    response_t resp = {0};
    ssize_t sent_bytes = send(sock_fd, cmd, strlen(cmd), 0);
    if (sent_bytes < 0)
    {
        error("Failed to send command to server.");
    }

    char resp_size_buf[4] = {0};
    ssize_t recv_bytes = recv_all(sock_fd, resp_size_buf, sizeof(resp_size_buf));
    if (recv_bytes != sizeof(resp_size_buf))
    {
        error("Failed to receive response size from server.");
    }
    resp.length = *(uint32_t *)resp_size_buf;
    resp.buffer = malloc(resp.length);
    if (!resp.buffer)
    {
        error("Failed to allocate memory for response.");
    }
    recv_bytes = recv_all(sock_fd, resp.buffer, resp.length);
    if (recv_bytes != resp.length)
    {
        error("Failed to receive complete response from server.");
    }
    return resp;
}

void print_banner()
{
    UNBUFF_PRINTF("\n");
    UNBUFF_PRINTF("%s                                                █ ████████████████████████████████████████████████  %s\n", KBRED, KNRM);
    UNBUFF_PRINTF("%s                             █ ████████████████████████████████████████████████████████████████████ %s\n", KBRED, KNRM);
    UNBUFF_PRINTF("%s    ███████████████████████████████████████████████████████████████████████████████████████████████ %s\n", KYEL, KNRM);
    UNBUFF_PRINTF("%s   █    ███   ██████████████████████████████        ██████████████████████   ██████████████████   █ %s\n", KYEL, KNRM);
    UNBUFF_PRINTF("%s  █      █   ██        █       ███      ██    ████   ██     ███       ██      █     ██      ██   ██ %s\n", KBYEL, KNRM);
    UNBUFF_PRINTF("%s  █   █      █   ██   ██   ██   █   ██   █   ████████   ███   █   ██   ██   ██    ██    ██   █   ██ %s\n", KBYEL, KNRM);
    UNBUFF_PRINTF("%s  █   ██     █   ██   █   ██   █    █    █    ██    █   ██   █   ██   ███  ███   ███   ██   ██   ██ %s\n", KBGRN, KNRM);
    UNBUFF_PRINTF("%s  █  ████   ███     █  █   ██   ███    ██████     █████    ████   ██   ███   ██   ████    ████   ██ %s\n", KBGRN, KNRM);
    UNBUFF_PRINTF("%s  █████████████████████████████████████████████████████████████████████████████████████████████████ %s\n", KBBLU, KNRM);
    UNBUFF_PRINTF("%s                        █ █████████████████████████████████████████████████████████████████████████ %s\n", KBBLU, KNRM);
    UNBUFF_PRINTF("%s                              █ ███████████████████████████████████████████████████████████████████ %s\n", KBMAG, KNRM);
    UNBUFF_PRINTF("%s                                                █ ████████████████████████████████████████████████  %s\n", KBMAG, KNRM);
    UNBUFF_PRINTF("                                                                                                    \n");
}

void login_superuser()
{
    char password_buf[64] = {0};
    UNBUFF_PRINTF("Enter superuser password: ");
    if (!fgets(password_buf, sizeof(password_buf), stdin))
    {
        error("Failed to read superuser password.");
    }
    trim_or_drain(password_buf, sizeof(password_buf));
    if (strcmp(password_buf, superuser_password) != 0)
    {
        error("Invalid superuser password.");
    }
    state.logged_in = 1;
    char *prefix = "SUPERUSER_LOGIN ";
    size_t cmd_len = strlen(prefix) + strlen(superuser_password) + 1;
    char *cmd_buf = malloc(cmd_len);
    if (!cmd_buf)
    {
        error("Failed to allocate memory for superuser login command.");
    }
    snprintf(cmd_buf, cmd_len, "%s%s", prefix, superuser_password);
    response_t resp = send_cmd(cmd_buf);
    if (resp.length == 0 || !resp.buffer)
    {
        SAFE_FREE(cmd_buf);
        error("Failed to receive superuser login response.");
    }
    if (strcmp(resp.buffer, "[ERROR]") == 0)
    {
        error(resp.buffer);
    }
    char new_token[65] = {0};
    sscanf(resp.buffer, "%64s", new_token);
    strncpy(state.superuser_token, new_token, sizeof(state.superuser_token) - 1);
    SAFE_FREE(cmd_buf);
    SAFE_FREE(resp.buffer);

    success_log("Superuser login successful!");
}

int handle_input()
{
    size_t selected = 0;

    enable_raw_mode();
    while (true)
    {
        int c;
        print_menu(selected);
        c = getchar();

        if (c == '\n' || c == '\r')
        {
            disable_raw_mode();
            UNBUFF_PRINTF(KCLEAR KHOME);
            return (int)selected;
        }
        if (c == 'q' || c == 'Q')
        {
            disable_raw_mode();
            UNBUFF_PRINTF(KCLEAR KHOME);
            return 7;
        }
        if (c == 'k' || c == 'K')
        {
            selected = (selected + MENU_ITEM_COUNT - 1) % MENU_ITEM_COUNT;
            continue;
        }
        if (c == 'j' || c == 'J')
        {
            selected = (selected + 1) % MENU_ITEM_COUNT;
            continue;
        }
        if (c == 27)
        {
            int c1 = getchar();
            if (c1 != '[')
            {
                disable_raw_mode();
                UNBUFF_PRINTF(KCLEAR KHOME);
                return 7;
            }

            int c2 = getchar();
            if (c2 == 'A')
            {
                selected = (selected + MENU_ITEM_COUNT - 1) % MENU_ITEM_COUNT;
            }
            else if (c2 == 'B')
            {
                selected = (selected + 1) % MENU_ITEM_COUNT;
            }
        }
    }
}

int handle_classic_input()
{
    char input_buf[32] = {0};
    char *endptr = NULL;

    print_classic_menu();
    if (!fgets(input_buf, sizeof(input_buf), stdin))
    {
        return 7;
    }
    trim_or_drain(input_buf, sizeof(input_buf));

    errno = 0;
    long parsed = strtol(input_buf, &endptr, 10);
    if (errno != 0 || endptr == input_buf)
    {
        return -1;
    }

    while (*endptr == ' ' || *endptr == '\t')
    {
        endptr++;
    }

    if (*endptr != '\n' && *endptr != '\0')
    {
        return -1;
    }

    return (int)parsed;
}

void wait_for_keypress()
{
    UNBUFF_PRINTF("\nPress any key to return to the menu...");
    enable_raw_mode();
    getchar();
    disable_raw_mode();
    UNBUFF_PRINTF(KCLEAR KHOME);
}

char *build_sql_cmd(const char *query)
{
    char *prefix = "SQL ";
    size_t cmd_len = strlen(prefix) + strlen(query) + 1;
    char *cmd_buf = malloc(cmd_len);
    if (!cmd_buf)
    {
        error("Failed to allocate memory for command buffer.");
    }
    snprintf(cmd_buf, cmd_len, "%s%s", prefix, query);
    return cmd_buf;
}

response_t query(const char *sql_query)
{
    char *cmd = build_sql_cmd(sql_query);
    response_t resp = send_cmd(cmd);
    SAFE_FREE(cmd);
    return resp;
}
void get_global_status()
{
    response_t resp = query(GET_GLOBAL_STATUS_QUERY);
    if (resp.length == 0 || !resp.buffer)
    {
        error("Failed to get global status from server.");
    }
    if (strcmp(resp.buffer, "[ERROR]") == 0)
    {
        error(resp.buffer);
    }
    UNBUFF_PRINTF("%s\n", resp.buffer);
    SAFE_FREE(resp.buffer);
}

bool has_free_hive_slot()
{
    return current_hive_array_state != (1UL << MAX_HIVES) - 1;
}

bool is_unused_hive_index(long index)
{
    if (index < 0 || index >= MAX_HIVES)
    {
        error("Hive index out of bounds.");
    }
    unsigned long bitmask = 1UL << index;
    return !(current_hive_array_state & bitmask);
}

void setbit(uint16_t *bit_array, size_t index)
{
    if (index >= MAX_HIVES || index < 0)
    {
        error("Hive index out of bounds for bit array.");
    }
    *bit_array |= (1UL << index);
}

void clearbit(uint16_t *bit_array, size_t index)
{
    if (index >= MAX_HIVES || index < 0)
    {
        error("Hive index out of bounds for bit array.");
    }
    *bit_array &= ~(1UL << index);
}

void create_hive()
{
    if (!has_free_hive_slot())
    {
        error("Maximum number of hives reached.");
    }
    UNBUFF_PRINTF("Enter hive index: ");
    char index_buf[4] = {0};
    if (!fgets(index_buf, sizeof(index_buf), stdin))
    {
        error("Failed to read hive index.");
    }
    trim_or_drain(index_buf, sizeof(index_buf));
    char *endptr = NULL;
    errno = 0;
    long index = strtol(index_buf, &endptr, 10);
    if (errno != 0 || endptr == index_buf || index < 0 || index >= MAX_HIVES || !is_unused_hive_index(index))
    {
        error("Invalid hive index.");
    }
    UNBUFF_PRINTF("Enter hive name size (0-64): ");
    hive_t *new_hive = malloc(sizeof(hive_t));
    if (!new_hive)
    {
        error("Failed to allocate memory for new hive.");
    }
    char size_buf[4] = {0};
    if (!fgets(size_buf, sizeof(size_buf), stdin))
    {
        error("Failed to read hive name size.");
    }
    trim_or_drain(size_buf, sizeof(size_buf));
    endptr = NULL;
    errno = 0;
    long size = strtol(size_buf, &endptr, 10);
    if (errno != 0 || endptr == size_buf || size <= 0 || size > 64)
    {
        error("Invalid hive name size.");
    }

    char *hive_name = malloc(size + 1);
    if (!hive_name)
    {
        error("Failed to allocate memory for hive name.");
    }
    UNBUFF_PRINTF("Enter hive name: ");
    if (!fgets(hive_name, size + 1, stdin))
    {
        error("Failed to read hive name.");
    }
    trim_or_drain(hive_name, size + 1);
    UNBUFF_PRINTF("Enter hive population (0-1000): ");
    if (!fgets(size_buf, sizeof(size_buf), stdin))
    {
        error("Failed to read hive size.");
    }
    trim_or_drain(size_buf, sizeof(size_buf));
    errno = 0;
    long population = strtol(size_buf, &endptr, 10);
    if (errno != 0 || endptr == size_buf || population < 0 || population > 1000)
    {
        error("Invalid hive population.");
    }
    new_hive->hive_name = hive_name;
    new_hive->population = (size_t)population;
    app_data.hives[index] = *new_hive;
    app_data.hives_name_sizes[index] = (uint32_t)size;
    SAFE_FREE(new_hive);
    setbit(&current_hive_array_state, index);
}

void delete_hive()
{
    UNBUFF_PRINTF("Enter hive index to delete: ");
    char index_buf[4] = {0};
    if (!fgets(index_buf, sizeof(index_buf), stdin))
    {
        error("Failed to read hive index.");
    }
    trim_or_drain(index_buf, sizeof(index_buf));
    char *endptr = NULL;
    errno = 0;
    long index = strtol(index_buf, &endptr, 10);
    if (errno != 0 || endptr == index_buf || index < 0 || index >= MAX_HIVES)
    {
        error("Invalid hive index.");
    }
    free(app_data.hives[index].hive_name);
    clearbit(&current_hive_array_state, index);
}

void edit_hive()
{
    UNBUFF_PRINTF("Enter hive index to edit: ");
    char index_buf[4] = {0};
    if (!fgets(index_buf, sizeof(index_buf), stdin))
    {
        error("Failed to read hive index.");
    }
    trim_or_drain(index_buf, sizeof(index_buf));
    char *endptr = NULL;
    errno = 0;
    long index = strtol(index_buf, &endptr, 10);
    if (errno != 0 || endptr == index_buf || is_unused_hive_index(index))
    {
        error("Invalid hive index.");
    }
    hive_t *hive = &app_data.hives[index];
    UNBUFF_PRINTF("Editing hive '%s' with population %zu\n", hive->hive_name, hive->population);
    UNBUFF_PRINTF("Enter new hive name size (0-128): ");
    char size_buf[4] = {0};
    if (!fgets(size_buf, sizeof(size_buf), stdin))
    {
        error("Failed to read hive name size.");
    }
    trim_or_drain(size_buf, sizeof(size_buf));
    endptr = NULL;
    errno = 0;
    long size = strtol(size_buf, &endptr, 10);
    if (errno != 0 || endptr == size_buf || size <= 0 || size > 128)
    {
        error("Invalid hive name size.");
    }
    char *new_name = malloc(size + 1);
    if (!new_name)
    {
        error("Failed to allocate memory for new hive name.");
    }
    UNBUFF_PRINTF("Enter new hive name: ");
    if (!fgets(new_name, size + 1, stdin))
    {
        error("Failed to read hive name.");
    }
    trim_or_drain(new_name, size + 1);
    UNBUFF_PRINTF("Enter new hive population (0-1000): ");
    if (!fgets(size_buf, sizeof(size_buf), stdin))
    {
        error("Failed to read hive population.");
    }
    trim_or_drain(size_buf, sizeof(size_buf));
    errno = 0;
    long population = strtol(size_buf, &endptr, 10);
    if (errno != 0 || endptr == size_buf || population < 0 || population > 1000)
    {
        error("Invalid hive population.");
    }
    // free(hive->hive_name);
    app_data.hives_name_sizes[index] = (uint32_t)size;
    hive->hive_name = new_name;
    hive->population = (size_t)population;
}

void rename_hive()
{
    UNBUFF_PRINTF("Enter hive index to rename: ");
    char index_buf[4] = {0};
    if (!fgets(index_buf, sizeof(index_buf), stdin))
    {
        error("Failed to read hive index.");
    }
    trim_or_drain(index_buf, sizeof(index_buf));
    char *endptr = NULL;
    errno = 0;
    long index = strtol(index_buf, &endptr, 10);
    if (errno != 0 || endptr == index_buf || is_unused_hive_index(index))
    {
        error("Invalid hive index.");
    }
    hive_t *hive = &app_data.hives[index];
    UNBUFF_PRINTF("Renaming hive '%s'\n", hive->hive_name);
    UNBUFF_PRINTF("Enter new hive name (length 0-%zu): ", app_data.hives_name_sizes[index]);
    if (!fgets(hive->hive_name, app_data.hives_name_sizes[index] + 1, stdin))
    {
        error("Failed to read hive name.");
    }
    trim_or_drain(hive->hive_name, app_data.hives_name_sizes[index] + 1);
}

void display_hive_info()
{
    UNBUFF_PRINTF("Enter hive index to display: ");
    char index_buf[4] = {0};
    if (!fgets(index_buf, sizeof(index_buf), stdin))
    {
        error("Failed to read hive index.");
    }
    trim_or_drain(index_buf, sizeof(index_buf));
    char *endptr = NULL;
    errno = 0;
    long index = strtol(index_buf, &endptr, 10);
    if (errno != 0 || endptr == index_buf || index < 0 || index > MAX_HIVES)
    {
        error("Invalid hive index.");
    }
    hive_t *hive = &app_data.hives[index];
    UNBUFF_PRINTF("Hive '%s' has population %zu\n", hive->hive_name, hive->population);
}

void reset_local_hive_data()
{
    for (size_t i = 0; i < MAX_HIVES; i++)
    {
        if (is_unused_hive_index(i))
        {
            continue;
        }
        SAFE_FREE(app_data.hives[i].hive_name);
    }

    memset(app_data.hives, 0, sizeof(app_data.hives));
    current_hive_array_state = 0;
}

void push_modifications()
{
    UNBUFF_PRINTF("Pushing modifications to server...\n");
    size_t session_id_len = strlen(current_session_id);
    char *cmd_start = "INSERT INTO new_hive_requests (session_id) VALUES ('";
    char *cmd_end = "');";
    size_t cmd_len = strlen(cmd_start) + session_id_len + strlen(cmd_end) + 1;
    char *cmd_buf = malloc(cmd_len);
    if (!cmd_buf)
    {
        error("Failed to allocate memory for command buffer.");
    }
    snprintf(cmd_buf, cmd_len, "%s%s%s", cmd_start, current_session_id, cmd_end);
    response_t resp = query(cmd_buf);
    if (resp.length == 0 || !resp.buffer)
    {
        SAFE_FREE(cmd_buf);
        error("Failed to push modifications to server.");
    }
    if (strcmp(resp.buffer, "[ERROR]") == 0)
    {
        error(resp.buffer);
    }
    UNBUFF_PRINTF("%s\n", resp.buffer);
    SAFE_FREE(resp.buffer);
    SAFE_FREE(cmd_buf);

    reset_local_hive_data();
}
void process_command(int command)
{
    UNBUFF_PRINTF("\n\n");
    switch (command)
    {
    case 0:
        get_global_status();
        break;
    case 1:
        create_hive();
        break;
    case 2:
        delete_hive();
        break;
    case 3:
        edit_hive();
        break;
    case 4:
        rename_hive();
        break;
    case 5:
        display_hive_info();
        break;
    case 6:
        push_modifications();
        break;
    case 7:
        login_superuser();
        break;
    case 8:
        UNBUFF_PRINTF("Exiting...\n");
        SAFE_FREE(current_session_id);
        for (size_t i = 0; i < MAX_HIVES; i++)
        {
            if (is_unused_hive_index(i))
            {
                continue;
            }
            SAFE_FREE(app_data.hives[i].hive_name);
        }
        exit(0);
    case 9:
        debug();
        break;
    default:
        UNBUFF_PRINTF("Invalid command!\n");
    }
}

bool login()
{
    int cred_len = strlen(app_credentials);
    if (cred_len == 0 || cred_len > 64)
    {
        error("Invalid application credentials length.");
    }
    char *app_credentials_buffer = malloc(cred_len + 1);
    if (!app_credentials_buffer)
    {
        error("Failed to allocate memory for application credentials.");
    }
    UNBUFF_PRINTF("Enter application credentials: ");
    if (!fgets(app_credentials_buffer, cred_len + 1, stdin))
    {
        SAFE_FREE(app_credentials_buffer);
        error("Failed to read application credentials.");
    }
    trim_or_drain(app_credentials_buffer, sizeof(app_credentials_buffer));
    if (strcmp(app_credentials_buffer, app_credentials) != 0)
    {
        SAFE_FREE(app_credentials_buffer);
        error("Invalid application credentials.");
    }
    SAFE_FREE(app_credentials_buffer);
    return true;
}

void choose_ui_mode()
{
    char mode_buf[16] = {0};

    while (true)
    {
        UNBUFF_PRINTF("NEW: Interactive UI? [Y/n]: ");
        if (!fgets(mode_buf, sizeof(mode_buf), stdin))
        {
            interactive_ui_enabled = true;
            return;
        }
        trim_or_drain(mode_buf, sizeof(mode_buf));

        if (mode_buf[0] == '\0' || mode_buf[0] == 'y' || mode_buf[0] == 'Y')
        {
            interactive_ui_enabled = true;
            return;
        }
        interactive_ui_enabled = false;
        return;
    }
}

void superuser_input()
{
    char cmd_buf[512] = {0};
    UNBUFF_PRINTF("[SUPERUSER] > ");
    if (!fgets(cmd_buf, sizeof(cmd_buf), stdin))
    {
        error("Failed to read superuser command.");
    }
    trim_or_drain(cmd_buf, sizeof(cmd_buf));
    if (!state.logged_in)
    {
        error("Not logged in as superuser.");
    }
    ssize_t cmd_len = sizeof(state.superuser_token) + strlen(cmd_buf) + 12;
    char *buf = malloc(cmd_len);
    if (buf == NULL)
    {
        error("Failed to allocate memory for superuser command buffer.");
    }
    snprintf(buf, cmd_len, "SUPERUSER %s %s", state.superuser_token, cmd_buf);
    response_t resp = send_cmd(buf);
    char new_token[65] = {0};
    sscanf(resp.buffer, "%64s", new_token);
    strncpy(state.superuser_token, new_token, sizeof(state.superuser_token) - 1);
    UNBUFF_PRINTF("%s\n", resp.buffer);
    SAFE_FREE(resp.buffer);
    SAFE_FREE(buf);
}

void regularuser_input()
{
    int command = interactive_ui_enabled ? handle_input() : handle_classic_input();
    process_command(command);
    if (interactive_ui_enabled)
    {
        wait_for_keypress();
    }
}

void generate_random_hex(char *buffer, size_t length)
{
    const char hex_chars[] = "0123456789abcdef";

    for (size_t i = 0; i < length; i++)
    {
        int random_index = rand() % 16;
        buffer[i] = hex_chars[random_index];
    }
    buffer[length] = '\0';
}

void debug()
{
    UNBUFF_PRINTF("debug");
}

void initialize_application_client(const char *server_ip, uint16_t server_port)
{
    srand((unsigned int)time(NULL));
    current_session_id = malloc(101);
    if (!current_session_id)
    {
        error("Failed to allocate memory for session ID.");
    }
    generate_random_hex(current_session_id, 100);

    struct addrinfo hints;
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    struct addrinfo *res;
    char port_str[6];
    snprintf(port_str, sizeof(port_str), "%u", server_port);
    if (getaddrinfo(server_ip, port_str, &hints, &res) != 0)
    {
        error("Failed to resolve server address.");
    }

    // sock_fd = socket(AF_INET, SOCK_STREAM, 0);
    // if (sock_fd < 0)
    // {
    //     error("Socket creation failed.");
    // }

    // if (connect(sock_fd, res->ai_addr, res->ai_addrlen) < 0)
    // {
    //     error("Connection to server failed.");
    // }

    // response_t resp = send_cmd("HEALTH_CHECK");
    // if (strcmp(resp.buffer, "OK") != 0)
    // {
    //     SAFE_FREE(resp.buffer);
    //     error("Server health check failed.");
    // }
    // SAFE_FREE(resp.buffer);
    // log_message("Server health check successful!");
    log_message("Application credentials required. Please log in to continue.\n");

    if (!login())
    {
        error("Failed to log in.");
    }
    choose_ui_mode();
}

int main(int argc, char *argv[])
{
    app_credentials = getenv("APP_CREDENTIALS");
    if (!app_credentials)
    {
        error("APP_CREDENTIALS environment variable not set.");
    }

    superuser_password = getenv("SUPERUSER_PASSWORD");
    if (!superuser_password)
    {
        error("SUPERUSER_PASSWORD environment variable not set.");
    }

    char *server_ip = getenv("SERVER_IP");
    if (!server_ip)
    {
        server_ip = "127.0.0.1";
    }

    char *server_port_str = getenv("SERVER_PORT");
    uint16_t server_port = 8080;
    if (server_port_str)
    {
        char *endptr = NULL;
        errno = 0;
        unsigned long parsed_port = strtoul(server_port_str, &endptr, 10);
        if (errno != 0 || endptr == server_port_str || *endptr != '\0' || parsed_port > 65535)
        {
            error("Invalid SERVER_PORT environment variable.");
        }
        server_port = (uint16_t)parsed_port;
    }
    UNBUFF_PRINTF("Welcome to the NanoControl Software!\n");

    print_banner();
    initialize_application_client(server_ip, server_port);
    while (1)
    {
        if (state.logged_in)
        {
            superuser_input();
        }
        else
        {
            regularuser_input();
        }
    }
    return 0;
}
