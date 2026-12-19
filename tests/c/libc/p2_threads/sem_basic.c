// FEATURES: libc.semaphore.sem_init libc.semaphore.sem_destroy libc.semaphore.sem_post libc.semaphore.sem_wait libc.semaphore.sem_trywait libc.semaphore.sem_getvalue
// Semaphore basics: post/wait handoff, trywait EAGAIN when empty, getvalue
// after posts, and destroy.
// ORACLE: any
// TIMEOUT: 20
#include <errno.h>
#include <pthread.h>
#include <semaphore.h>
#include "aux/p2t.h"

static sem_t g_sem;
static p2t_gate_t g_got;

static void *waiter(void *arg)
{
    p2t_slot_t *s = arg;
    if (sem_wait(&g_sem) != 0) { s->err = 1; return 0; }
    p2t_gate_open(&g_got);
    return 0;
}

int main(void)
{
    pthread_t t;
    p2t_slot_t s = { 0, 0 };
    int v = -1;

    if (sem_init(&g_sem, 0, 0) != 0) return 1;
    if (sem_getvalue(&g_sem, &v) != 0 || v != 0) return 2;
    if (sem_trywait(&g_sem) != -1 || errno != EAGAIN) return 3;

    if (sem_post(&g_sem) != 0) return 4;
    if (sem_getvalue(&g_sem, &v) != 0 || v != 1) return 5;
    if (sem_wait(&g_sem) != 0) return 6;
    if (sem_getvalue(&g_sem, &v) != 0 || v != 0) return 7;

    /* cross-thread handoff: the worker blocks in sem_wait until we post */
    if (p2t_gate_init(&g_got) != 0) return 8;
    if (pthread_create(&t, 0, waiter, &s) != 0) return 9;
    p2t_sleep_ms(50);
    if (p2t_gate_opened(&g_got)) return 10;   /* passed without a post */
    if (sem_post(&g_sem) != 0) return 11;
    if (pthread_join(t, 0) != 0) return 12;
    if (s.err != 0) return 13 + s.err;
    if (sem_destroy(&g_sem) != 0) return 14;
    return 0;
}
