#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

#define UNBUFF_PRINTF(...)   \
    do                       \
    {                        \
        printf(__VA_ARGS__); \
        fflush(stdout);      \
    } while (0)

void loading(const char *message, float duration)
{
    const char *dots[] = {"", ".", "..", "..."};
    UNBUFF_PRINTF("\n");
    for (int i = 0; i < (int)(4 * duration); i++)
    {
        UNBUFF_PRINTF("\033[A\r\033[K%s%s\033[B\r", message, dots[i % 4]);
        fflush(stdout);
        usleep(250000);
    }
    UNBUFF_PRINTF("\033[A\r\033[K%s...\033[B\r", message);
}
int main(void)
{
    UNBUFF_PRINTF("Enter state key to deploy nanobots: ");
    char *input = malloc(256 * sizeof(char));
    fgets(input, 256, stdin);
    loading("Deploying nanobots to target location", 2);
    UNBUFF_PRINTF("[ERROR] Nanobots already deployed to target location.\n");
    loading("Deploying nanobots to secondary location", 1.1);
    UNBUFF_PRINTF("[ERROR] Nanobots already deployed to secondary location.\n");
    loading("Enumerating deployment locations", 1);
    UNBUFF_PRINTF("\tSUMMER CAMP: 85 LOCATIONS\n");
    usleep(500000);
    UNBUFF_PRINTF("\tNORTH AMERICA: 0 LOCATIONS\n");
    usleep(250000);
    UNBUFF_PRINTF("\tSOUTH AMERICA: 0 LOCATIONS\n");
    usleep(250000);
    UNBUFF_PRINTF("\tEUROPE: 0 LOCATIONS\n");
    usleep(250000);
    UNBUFF_PRINTF("\tASIA: 0 LOCATIONS\n");
    usleep(250000);
    UNBUFF_PRINTF("\tAFRICA: 0 LOCATIONS\n");
    loading("Attempting to deploy to [SUMMER CAMP]", 3.5);
    UNBUFF_PRINTF("[ERROR] Nanobots already deployed to every [SUMMER CAMP] location.\n");
    UNBUFF_PRINTF("Deployment failed for the following reason(s):\n");
    UNBUFF_PRINTF("\tNANOBOTS_ALREADY_DEPLOYED_TO_TARGET_LOCATION\n");
    UNBUFF_PRINTF("\tNANOBOTS_ALREADY_DEPLOYED_TO_SECONDARY_LOCATION\n");
    UNBUFF_PRINTF("\tNANOBOTS_ALREADY_DEPLOYED_TO_ALL_LOCATIONS\n");
    free(input);
    return 0;
}
