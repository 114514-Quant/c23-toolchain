#define _POSIX_C_SOURCE 200809L
// FEATURES: libc.semaphore.sem_init libc.semaphore.sem_wait libc.semaphore.sem_post libc.pthread.pthread_create libc.pthread.pthread_join
// Four consumers queue in sem_wait before any producer runs; four producers
// then post 250 tokens each.  Every consumer must wake and consume exactly
// 250 tokens — a lost wakeup would hang the test (timeout) or miscount.
// ORACLE: any
#include <semaphore.h>
#include <pthread.h>
#include <stdio.h>

#define PER_THREAD 250
#define NPROD 4
#define NCONS 4

static sem_t s;
static volatile int consumed[NCONS];

static void *producer(void *arg)
{
    (void)arg;
    for (int i = 0; i < PER_THREAD; i++)
        sem_post(&s);
    return 0;
}

static void *consumer(void *arg)
{
    long id = (long)arg;
    for (int i = 0; i < PER_THREAD; i++) {
        if (sem_wait(&s) != 0)
            return (void *)2;
        consumed[id]++;
    }
    return 0;
}

int main(void)
{
    pthread_t tp[NPROD], tc[NCONS];
    void *res;

    if (sem_init(&s, 0, 0) != 0)
        return 3;
    /* consumers start first, so they queue in sem_wait before any post */
    for (long i = 0; i < NCONS; i++)
        if (pthread_create(&tc[i], 0, consumer, (void *)i) != 0)
            return 4;
    for (int i = 0; i < NPROD; i++)
        if (pthread_create(&tp[i], 0, producer, 0) != 0)
            return 4;
    for (int i = 0; i < NPROD; i++)
        if (pthread_join(tp[i], &res) != 0 || res != 0)
            return 5;
    for (int i = 0; i < NCONS; i++) {
        if (pthread_join(tc[i], &res) != 0)
            return 6;
        if (consumed[i] != PER_THREAD) {
            printf("consumer %d consumed %d, expected %d\n", i, consumed[i], PER_THREAD);
            return 1;
        }
    }
    sem_destroy(&s);
    return 0;
}
