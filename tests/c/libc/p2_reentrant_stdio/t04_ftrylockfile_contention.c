// FEATURES: libc.stdio.fopen libc.stdio.fputs libc.stdio.fclose libc.stdio.fread libc.stdio_posix.flockfile libc.stdio_posix.ftrylockfile libc.stdio_posix.funlockfile libc.pthread.pthread_create libc.pthread.pthread_join libc.semaphore.sem_init libc.semaphore.sem_destroy libc.semaphore.sem_post libc.semaphore.sem_wait
// While the main thread holds the stream lock, a child's ftrylockfile must
// fail; after the main thread releases, the child's ftrylockfile must
// succeed.  Ordered with semaphores so the checks are deterministic.
// ORACLE: any
// TIMEOUT: 20

#define _GNU_SOURCE
#include <stdio.h>
#include <pthread.h>
#include <semaphore.h>
#include "aux/p2rs.h"

static FILE *g_f;
static sem_t s_child_tried, s_released, s_child_done;

static void *child(void *arg)
{
    p2rs_slot_t *s = arg;

    if (sem_wait(&s_child_tried) != 0) {
        s->err = 1;
        return 0;
    }
    /* Main still holds the lock: a non-recursive trylock must fail. */
    if (ftrylockfile(g_f) == 0) {
        funlockfile(g_f);
        s->err = 2;
        return 0;
    }
    if (sem_post(&s_released) != 0) {
        s->err = 3;
        return 0;
    }
    if (sem_wait(&s_child_tried) != 0) {   /* reuse: main re-armed below */
        s->err = 4;
        return 0;
    }
    /* Main has released: the trylock must now succeed. */
    if (ftrylockfile(g_f) != 0) {
        s->err = 5;
        return 0;
    }
    if (fputs("child\n", g_f) < 0) {
        funlockfile(g_f);
        s->err = 6;
        return 0;
    }
    funlockfile(g_f);
    if (sem_post(&s_child_done) != 0) {
        s->err = 7;
        return 0;
    }
    return 0;
}

int main(void)
{
    pthread_t t;
    p2rs_slot_t slot = {0, 0};
    char line[16];

    if (sem_init(&s_child_tried, 0, 0) != 0)
        return 1;
    if (sem_init(&s_released, 0, 0) != 0)
        return 2;
    if (sem_init(&s_child_done, 0, 0) != 0)
        return 3;

    g_f = fopen("t04.dat", "w");
    if (g_f == NULL)
        return 4;

    flockfile(g_f);
    /* Recursive path: the holder's own trylock succeeds. */
    if (ftrylockfile(g_f) != 0)
        return 5;
    if (fputs("held\n", g_f) < 0)
        return 6;

    if (pthread_create(&t, 0, child, &slot) != 0)
        return 7;

    /* Child tried and failed while we hold the lock (twice). */
    if (sem_post(&s_child_tried) != 0)
        return 8;
    if (sem_wait(&s_released) != 0)
        return 9;

    /* Drop the recursion depth (two acquires), then signal the child. */
    funlockfile(g_f);
    funlockfile(g_f);
    if (sem_post(&s_child_tried) != 0)
        return 10;
    if (sem_wait(&s_child_done) != 0)
        return 11;
    if (pthread_join(t, 0) != 0)
        return 12;
    if (slot.err != 0)
        return P2RS_ENC(0, slot.err);
    if (fclose(g_f) != 0)
        return 13;

    g_f = fopen("t04.dat", "r");
    if (g_f == NULL)
        return 14;
    if (fgets(line, sizeof line, g_f) == NULL || strcmp(line, "held\n") != 0)
        return 15;
    if (fgets(line, sizeof line, g_f) == NULL || strcmp(line, "child\n") != 0)
        return 16;
    if (fgets(line, sizeof line, g_f) != NULL)
        return 17;
    fclose(g_f);
    remove("t04.dat");

    sem_destroy(&s_child_tried);
    sem_destroy(&s_released);
    sem_destroy(&s_child_done);
    return 0;
}
