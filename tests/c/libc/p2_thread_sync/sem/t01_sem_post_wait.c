// FEATURES: libc.semaphore.sem_init libc.semaphore.sem_wait libc.semaphore.sem_post libc.semaphore.sem_destroy
// A semaphore hands work from one thread to another: the consumer blocks in
// sem_wait until the producer posts, exactly once.
// ORACLE: any
#include <pthread.h>
#include <semaphore.h>

static sem_t s;
static volatile int got, err;

static void *consumer(void *arg)
{
    (void)arg;
    if (sem_wait(&s) != 0) { err = 1; return 0; }
    got = 1;
    return 0;
}

int main(void)
{
    pthread_t t;
    if (sem_init(&s, 0, 0) != 0)
        return 2;
    if (pthread_create(&t, 0, consumer, 0) != 0)
        return 3;
    if (sem_post(&s) != 0)
        return 4;
    if (pthread_join(t, 0) != 0)
        return 5;
    if (err)
        return err;
    if (!got)
        return 6;
    if (sem_destroy(&s) != 0)
        return 7;
    return 0;
}
