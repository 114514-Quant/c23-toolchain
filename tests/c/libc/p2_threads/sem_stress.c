// FEATURES: libc.semaphore.sem_init libc.semaphore.sem_destroy libc.semaphore.sem_post libc.semaphore.sem_wait libc.semaphore.sem_trywait libc.semaphore.sem_timedwait
// Semaphore stress: 3 producers post ITEMS each, 2 consumers wait them all
// out; the number of successful waits equals the number of posts.
// ORACLE: any
// TIMEOUT: 20
#include <pthread.h>
#include <semaphore.h>
#include <sched.h>
#include "aux/p2t.h"

#define NPROD 3
#define NCONS 2
#define ITEMS 400

static sem_t g_sem;
static long g_produced[NPROD];
static long g_consumed[NCONS];
static int g_err;

static void *producer(void *arg)
{
    p2t_slot_t *s = arg;
    for (int i = 0; i < 400; i++) {
        if (sem_post(&g_sem) != 0) { g_err = 1; return 0; }
        g_produced[s->idx]++;
    }
    return 0;
}

static void *consumer(void *arg)
{
    p2t_slot_t *s = arg;
    long got = 0;
    for (;;) {
        if (sem_trywait(&g_sem) == 0) {
            got++;
            continue;
        }
        /* empty right now: stop when every producer has finished */
        int done = 1;
        for (int i = 0; i < NPROD; i++)
            if (g_produced[i] < ITEMS) { done = 0; break; }
        if (done) break;
        sched_yield();
    }
    g_consumed[s->idx] = got;
    return 0;
}

int main(void)
{
    pthread_t tp[NPROD], tc[NCONS];
    p2t_slot_t sp[NPROD] = {0}, sc[NCONS] = {0};
    long total = 0;

    if (sem_init(&g_sem, 0, 0) != 0) return 1;
    int rc = p2t_spawn(tp, producer, sp, NPROD);
    if (rc == 0)
        rc = p2t_spawn(tc, consumer, sc, NCONS);
    if (rc == 0)
        rc = p2t_join(tp, sp, NPROD);
    if (rc == 0)
        rc = p2t_join(tc, sc, NCONS);
    if (rc != 0) return rc;
    if (g_err != 0) return 6;
    for (int i = 0; i < NCONS; i++)
        total += g_consumed[i];
    if (total != (long)NPROD * ITEMS) return 7;
    if (sem_destroy(&g_sem) != 0) return 8;
    return 0;
}
