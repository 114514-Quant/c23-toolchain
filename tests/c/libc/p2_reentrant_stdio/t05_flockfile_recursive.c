// FEATURES: libc.stdio.fopen libc.stdio.fputs libc.stdio.fclose libc.stdio.fread libc.stdio_posix.flockfile libc.stdio_posix.ftrylockfile libc.stdio_posix.funlockfile libc.pthread.pthread_create libc.pthread.pthread_join libc.sched.sched_yield
// flockfile is recursive: the holder re-acquires it (flockfile and a
// successful ftrylockfile both count) and must release it once per acquire.
// A child thread spinning on ftrylockfile only takes over after the holder
// drops the last acquire.
// ORACLE: any
// TIMEOUT: 20

#define _GNU_SOURCE
#include <stdio.h>
#include <string.h>
#include <pthread.h>
#include "aux/p2rs.h"

static FILE *g_f;

static void *child(void *arg)
{
    p2rs_slot_t *s = arg;

    /* Spin until the main thread has dropped all four acquires. */
    for (int i = 0; i < 100000; i++) {
        if (ftrylockfile(g_f) == 0) {
            if (fputs("child\n", g_f) < 0) {
                funlockfile(g_f);
                s->err = 2;
                return 0;
            }
            funlockfile(g_f);
            return 0;
        }
        sched_yield();
    }
    s->err = 1;         /* never took over: the lock was never released */
    return 0;
}

int main(void)
{
    pthread_t t;
    p2rs_slot_t slot = {0, 0};
    char line[16];

    g_f = fopen("t05.dat", "w");
    if (g_f == NULL)
        return 1;

    /* Depth 4: three flockfile plus one successful ftrylockfile. */
    flockfile(g_f);
    flockfile(g_f);
    flockfile(g_f);
    if (ftrylockfile(g_f) != 0)
        return 2;
    if (fputs("d4\n", g_f) < 0)
        return 3;

    if (pthread_create(&t, 0, child, &slot) != 0)
        return 4;
    for (int i = 0; i < 8; i++)
        sched_yield();

    funlockfile(g_f);
    funlockfile(g_f);
    funlockfile(g_f);
    funlockfile(g_f);
    if (pthread_join(t, 0) != 0)
        return 5;
    if (slot.err != 0)
        return P2RS_ENC(0, slot.err);
    if (fclose(g_f) != 0)
        return 6;

    g_f = fopen("t05.dat", "r");
    if (g_f == NULL)
        return 7;
    if (fgets(line, sizeof line, g_f) == NULL || strcmp(line, "d4\n") != 0)
        return 8;
    if (fgets(line, sizeof line, g_f) == NULL || strcmp(line, "child\n") != 0)
        return 9;
    if (fgets(line, sizeof line, g_f) != NULL)
        return 10;
    fclose(g_f);
    remove("t05.dat");
    return 0;
}
