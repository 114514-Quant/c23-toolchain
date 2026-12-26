// FEATURES: libc.semaphore.sem_init libc.semaphore.sem_wait libc.semaphore.sem_post libc.pthread.pthread_create libc.pthread.pthread_join
/* rv10 — PH2-PTHREAD-SYNC: sem_wait can miss a wakeup (lost wakeup race).
 *
 * libc/src/thread/sync/sem.c sem_wait/sem_timedwait re-load the semaphore
 * value for the futex call instead of sleeping on the value observed by the
 * check:
 *
 *     if (__a_cas(&sem->__i[0], 0, -1) == 0) return 0;        // check
 *     __futex_wait(&sem->__i[0], __a_load(&sem->__i[0]), 0);  // re-load!
 *
 * If a sem_post lands between the re-load and the futex syscall, the waiter
 * queues with val == the *current* (already posted) value; the post's
 * FUTEX_WAKE fired before the waiter queued, so the waiter sleeps forever.
 *
 * Reproduction: 4 producers post 250 each while 4 consumers sem_wait 250 each
 * under heavy contention.  A lost wakeup leaves a consumer blocked forever
 * (timeout); on glibc the stress always completes and the total is exact.
 */
// TIMEOUT: 5
#include <stdio.h>

typedef unsigned long pthread_t;
typedef struct { int __i[8]; } sem_t;
extern int pthread_create(pthread_t *, const void *, void *(*)(void *), void *);
extern int pthread_join(pthread_t, void **);
extern int sem_init(sem_t *, int, unsigned int);
extern int sem_wait(sem_t *);
extern int sem_post(sem_t *);
extern int sem_destroy(sem_t *);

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
        if (res != 0) {
            printf("consumer %d stuck in sem_wait (lost wakeup)\n", i);
            return 1;
        }
    }
    for (int i = 0; i < NCONS; i++)
        if (consumed[i] != PER_THREAD) {
            printf("consumer %d consumed %d, expected %d\n", i, consumed[i], PER_THREAD);
            return 1;
        }
    sem_destroy(&s);
    return 0;
}
