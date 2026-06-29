/*
 * utmp_presence.c
 *
 * Writes a USER_PROCESS utmp entry so that `finger @host` lists the given
 * user as logged in, then sleeps forever to keep the pid alive.
 *
 * Usage: utmp_presence <username> <host>
 * Example: utmp_presence mblanchard localhost
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <utmpx.h>

int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr, "usage: %s <username> <host>\n", argv[0]);
        return 1;
    }

    struct utmpx ut;
    memset(&ut, 0, sizeof(ut));

    ut.ut_type = USER_PROCESS;
    ut.ut_pid  = getpid();
    strncpy(ut.ut_user, argv[1], sizeof(ut.ut_user) - 1);
    /* ut_line left empty — finger skips the tty stat, avoiding /dev path issues */
    strncpy(ut.ut_id,   "p0",    sizeof(ut.ut_id)   - 1);
    strncpy(ut.ut_host, argv[2], sizeof(ut.ut_host) - 1);

    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    ut.ut_tv.tv_sec  = (typeof(ut.ut_tv.tv_sec))ts.tv_sec;
    ut.ut_tv.tv_usec = (typeof(ut.ut_tv.tv_usec))(ts.tv_nsec / 1000);

    setutxent();
    pututxline(&ut);
    endutxent();

    for (;;)
        pause();
}
