// FEATURES: libc.semaphore.sem_init libc.semaphore.sem_wait libc.semaphore.sem_post libc.semaphore.sem_getvalue
// Two threads exchange 10000 tokens through one semaphore; the final value
// is back to zero and every token was consumed exactly once.
// ORACLE: any
#include <semaphore.h>
#include <pthread.h>

#define TOKENS 10000

static sem_t s;
static volatile long consumed;
static int err;

static void *producer(void *arg)
{
    (void)arg;
    for (int i = 0; i < TOKENS; i++)
        if (sem_post(&s) != 0) { err = 1; return 0; }
    return 0;
}

static void *consumer(void *arg)
{
    (void)arg;
    for (int i = 0; i < TOKENS; i++) {
        if (sem_wait(&s) != 0) { err = 2; return 0; }
        consumed++;
    }
    return 0;
}

int main(void)
{
    pthread_t p, c;
    int v;
    if (sem_init(&s, 0, 0) != 0)
        return 3;
    if (pthread_create(&p, 0, producer, 0) != 0)
        return 4;
    if (pthread_create(&c, 0, consumer, 0) != 0)
        return 5;
    if (pthread_join(p, 0) != 0)
        return 6;
    if (pthread_join(c, 0) != 0)
        return 7;
    if (err)
        return err;
    if (consumed != TOKENS)
        return 8;
    if (sem_getvalue(&s, &v) != 0 || v != 0)
        return 9;
    return 0;
}
