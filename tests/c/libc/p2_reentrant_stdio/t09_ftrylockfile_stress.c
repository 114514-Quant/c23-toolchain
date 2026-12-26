// FEATURES: libc.stdio.fopen libc.stdio.fclose libc.stdio_posix.ftrylockfile libc.stdio_posix.funlockfile libc.pthread.pthread_create libc.pthread.pthread_join
// Contention stress: four threads hammer ftrylockfile on one stream.  Every
// successful trylock must also succeed recursively, and the shared counter
// (updated only while the stream lock is held) must equal the total number
// of successful trylock acquisitions across all threads.
// ORACLE: any
// TIMEOUT: 20

#define _GNU_SOURCE
#include <stdio.h>
#include <string.h>
#include <pthread.h>
#include "aux/p2rs.h"

#define ITERS 300
#define NTHREADS 4

static FILE *g_f;
static long g_counter;
static long g_success[NTHREADS];

static void *worker(void *arg)
{
    p2rs_slot_t *s = arg;

    for (int i = 0; i < ITERS; i++) {
        if (ftrylockfile(g_f) == 0) {
            /* Recursive re-acquire must succeed for the holder. */
            if (ftrylockfile(g_f) != 0) {
                funlockfile(g_f);
                s->err = 2;
                return 0;
            }
            g_counter++;            /* protected by the stream lock */
            funlockfile(g_f);
            funlockfile(g_f);
            g_success[s->idx]++;
        }
    }
    return 0;
}

int main(void)
{
    pthread_t t[NTHREADS];
    p2rs_slot_t slots[NTHREADS];
    long total = 0;
    int rc;

    g_f = fopen("t09.dat", "w");
    if (g_f == NULL)
        return 1;
    rc = p2rs_spawn(t, worker, slots, NTHREADS);
    if (rc != 0)
        return rc;
    rc = p2rs_join(t, slots, NTHREADS);
    if (rc != 0)
        return rc;
    if (fclose(g_f) != 0)
        return 2;

    for (int i = 0; i < NTHREADS; i++)
        total += g_success[i];
    if (total == 0)
        return 3;                   /* lock was never contended successfully */
    if (total != g_counter)
        return 4;                   /* counter updates raced the lock */
    remove("t09.dat");
    return 0;
}
