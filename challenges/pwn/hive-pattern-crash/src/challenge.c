#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

char *banner = 
" _   _ _____     _______   ____   _  _____ _____ _____ ____  _   _ \n"
"| | | |_ _\\ \\   / / ____| |  _ \\ / \\|_   _|_   _| ____|  _ \\| \\ | |\n"
"| |_| || | \\ \\ / /|  _|   | |_) / _ \\ | |   | | |  _| | |_) |  \\| |\n"
"|  _  || |  \\ V / | |___  |  __/ ___ \\| |   | | | |___|  _ <| |\\  |\n"
"|_|_|_|___|  \\_/ _|_____|_|_| /_/   \\_\\_|   |_| |_____|_| \\_\\_| \\_|\n"
"\n"                       
"   [@-@]              (              [@-@]\n"
"    |█|               )               |█|\n"
"   <| |>             (  (            <| |>\n"
"    ^^^               )               ^^^\n"
"                 (    (  \n"
"                  ) /\\ -   \n"
"                (  // | (`'\n"
"   [@-@]     _ -.;_/ \\\\--._      [@-@]\n"
"    |█|     (_;-// | \\ \\-'.\\      |█|\n"
"   <| |>    ( `.__ _  ___,')     <| |>\n"
"    ^^^      `'(_ )_)(_)_)'       ^^^\n";

int max_tentative = 3;

void setup() {
    setbuf(stdin, NULL);
    setbuf(stdout, NULL);
    setbuf(stderr, NULL);
}

void win() {
    system("/bin/sh");
}

int choice_orchester() {
    char input[128];
    int nombre;
    int tentative = 0;

    while (tentative < max_tentative) {
        printf("\nChoose an orchester (1 to 4): ");

        if (fgets(input, sizeof(input), stdin) == NULL) {
            exit(1);
        }

        if (sscanf(input, "%d", &nombre) == 1 && nombre >= 1 && nombre <= 4) {
            printf("Orchester %d... that's not the one hiding the secret.\n", nombre);
            return nombre;
        }

        tentative++;

        printf(input);

        if (tentative < max_tentative) {
            printf("Attempts remaining: %d\n", max_tentative - tentative);
        }
    }

    puts("\nYou're not a very good detective, are you?");
    exit(1);
}

int main() {
    setup();
    printf("%s", banner);
    choice_orchester();
    return 0;
}