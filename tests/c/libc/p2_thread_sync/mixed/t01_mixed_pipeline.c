#define _GNU_SOURCE 1
// FEATURES: libc.pthread.pthread_mutex_lock libc.pthread.pthread_cond_wait libc.pthread.pthread_cond_signal libc.semaphore.sem_post libc.semaphore.sem_wait libc.pthread.pthread_barrier_wait
// A small pipeline: two producers push tokens through a semaphore, a consumer
// drains them under a mutex, and the producers meet main at a barrier.
// ORACLE: any
#include <pthread.h>
#include <semaphore.h>

#define TOKENS 500
#define NPROD 2

static sem_t slots;
static pthread_mutex_t m;
static pthread_barrier_t prod_bar;
static long consumed_total;
static volatile int err;

static void *producer(void *arg)
{
    (void)arg;
    for (int i = 0; i < 500; i++)
        if (sem_post(&slots) != 0) { err = 1; return 0; }
    if (pthread_barrier_wait(&prod_bar) != 0 && err)
        err = 5;
    return 0;
}

static void *consumer(void *arg)
{
    (void)arg;
    for (int i = 0; i < NPROD * 500; i++) {
        if (sem_wait(&slots) != 0) { err = 2; return 0; }
        if (pthread_mutex_lock(&m) != 0) { err = 3; return 0; }
        consumed_total++;
        pthread_mutex_unlock(&m);
    }
    return 0;
}

int main(void)
{
    pthread_t p[NPROD], c;

    if (sem_init(&slots, 0, 0) != 0)
        return 4;
    if (pthread_mutex_init(&m, 0) != 0)
        return 5;
    if (pthread_barrier_init(&prod_bar, 0, NPROD + 1) != 0)
        return 6;

    if (pthread_create(&c, 0, consumer, 0) != 0)
        return 7;
    for (int i = 0; i < NPROD; i++)
        if (pthread_create(&p[i], 0, producer, 0) != 0)
            return 8;

    /* main joins the producers at the barrier (NPROD + 1 members) */
    if (pthread_barrier_wait(&prod_bar) != 0 && err)
        return 10;
    for (int i = 0; i < NPROD; i++)
        pthread_join(p[i], 0);
    if (pthread_join(c, 0) != 0)
        return 11;
    if (err)
        return err;
    if (consumed_total != (long)NPROD * 500)
        return 12;
    return 0;
}
