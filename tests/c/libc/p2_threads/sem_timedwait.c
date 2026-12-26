// FEATURES: libc.semaphore.sem_init libc.semaphore.sem_destroy libc.semaphore.sem_post libc.semaphore.sem_wait libc.semaphore.sem_timedwait
// sem_timedwait: returns ETIMEDOUT on an empty semaphore with a short
// deadline (and not before it), succeeds once posted, and ETIMEDOUT
// immediately for a deadline in the past.
// ORACLE: any
// TIMEOUT: 20
#define _GNU_SOURCE
#include <errno.h>
#include <pthread.h>
#include <semaphore.h>
#include <time.h>
#include "aux/p2t.h"

static sem_t g_sem;

int main(void)
{
    struct timespec t0, t1, dl;
    int v = -1;

    if (sem_init(&g_sem, 0, 0) != 0) return 1;

    /* deadline in the past */
    dl = p2t_deadline_ms(0);
    dl.tv_sec -= 1;
    if (sem_timedwait(&g_sem, &dl) != -1 || errno != ETIMEDOUT) return 2;

    /* short future deadline: ETIMEDOUT, not before the deadline */
    timespec_get(&t0, TIME_UTC);
    dl = p2t_deadline_ms(20);
    if (sem_timedwait(&g_sem, &dl) != -1 || errno != ETIMEDOUT) return 3;
    timespec_get(&t1, TIME_UTC);
    if (p2t_elapsed_ms(&t0, &t1) < 20) return 4;

    /* posted before the deadline: succeeds */
    dl = p2t_deadline_ms(10000);
    if (sem_post(&g_sem) != 0) return 5;
    if (sem_timedwait(&g_sem, &dl) != 0) return 6;
    if (sem_getvalue(&g_sem, &v) != 0 || v != 0) return 7;
    if (sem_destroy(&g_sem) != 0) return 8;
    return 0;
}
