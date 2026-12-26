// FEATURES: libc.stdio.fopen libc.stdio.fputs libc.stdio.fclose libc.stdio_posix.flockfile libc.stdio_posix.funlockfile libc.pthread.pthread_create libc.pthread.pthread_join libc.semaphore.sem_init libc.semaphore.sem_destroy libc.semaphore.sem_post libc.semaphore.sem_wait
// fclose must respect the stream lock: while another thread holds the stream
// with flockfile, fclose blocks until that thread releases.  The child marks
// the handoff with a flag set before its funlockfile, so fclose returning
// proves the release happened first.
// ORACLE: any
// TIMEOUT: 20

#define _GNU_SOURCE
#include <stdio.h>
#include <pthread.h>
#include <semaphore.h>
#include "aux/p2rs.h"

static FILE *g_f;
static sem_t s_held, s_done;
static volatile int g_released;

static void *holder(void *arg)
{
    p2rs_slot_t *s = arg;

    flockfile(g_f);
    if (fputs("held\n", g_f) < 0) {
        funlockfile(g_f);
        s->err = 1;
        return 0;
    }
    if (sem_post(&s_held) != 0) {
        funlockfile(g_f);
        s->err = 2;
        return 0;
    }
    p2rs_sleep_ms(120);
    g_released = 1;         /* set BEFORE the release, never after */
    funlockfile(g_f);
    return 0;
}

int main(void)
{
    pthread_t t;
    p2rs_slot_t slot = {0, 0};
    char line[16];

    if (sem_init(&s_held, 0, 0) != 0)
        return 1;
    if (sem_init(&s_done, 0, 0) != 0)
        return 2;

    g_released = 0;
    g_f = fopen("t08.dat", "w");
    if (g_f == NULL)
        return 3;

    if (pthread_create(&t, 0, holder, &slot) != 0)
        return 4;

    /* Wait until the child holds the lock, then fclose must block until the
     * child releases. */
    if (sem_wait(&s_held) != 0)
        return 5;
    if (fclose(g_f) != 0)
        return 6;
    if (pthread_join(t, 0) != 0)
        return 7;
    if (slot.err != 0)
        return P2RS_ENC(0, slot.err);
    if (!g_released)
        return 8;           /* fclose returned while the lock was still held */

    g_f = fopen("t08.dat", "r");
    if (g_f == NULL)
        return 9;
    if (fgets(line, sizeof line, g_f) == NULL || strcmp(line, "held\n") != 0)
        return 10;
    fclose(g_f);
    remove("t08.dat");

    sem_destroy(&s_held);
    sem_destroy(&s_done);
    return 0;
}
