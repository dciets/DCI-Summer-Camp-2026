#ifndef FLAG
#define FLAG "DCI{FAKE_FLAG}"
#endif

#include <stdio.h>
#include <time.h>
const int START_TIMESTAMP = 1755994056;

int main(void)
{
    int current_timestamp = time(NULL);
    int elapsed_time = current_timestamp - START_TIMESTAMP;

    int days = elapsed_time / (24 * 3600);
    elapsed_time = elapsed_time % (24 * 3600);
    int hours = elapsed_time / 3600;
    elapsed_time = elapsed_time % 3600;
    int minutes = elapsed_time / 60;
    int seconds = elapsed_time % 60;
    printf("The NanoControl nanobot behavioral simulation is now finished.\n");
    printf("If the results of the simulation are satisfactory, the deployment of the nanobots will be initiated.\n");
    printf("Simulation statistics:\n");
    printf("\tThe simulation has been running for %d days, %d hours, %d minutes, and %d seconds.\n", days, hours, minutes, seconds);
    printf("\tThe simulation has been running for a total of %d seconds.\n", current_timestamp - START_TIMESTAMP);
    printf("\tNumber of nanobots simulated: 194 039 834\n");
    printf("\tNumber of nanobots hives simulated: 944 493\n");
    printf("\tAverage nanobot hive CPU usage: 85.3%%\n");
    printf("\tAverage nanobot hive memory usage: 512 GB\n");
    printf("\tAverage nanobot hive network usage: 126 Gbps\n");
    printf("\tNanobot hive uptime: 99.99%%\n");
    printf("\nIf you want to deploy the nanobots with the current simulation results, use the following state key: %s\n", FLAG);
    return 0;
}
