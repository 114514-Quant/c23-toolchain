#define _GNU_SOURCE 1
// FEATURES: libc.pthread.pthread_mutexattr_settype libc.pthread.pthread_mutex_lock libc.pthread.pthread_mutex_trylock libc.pthread.pthread_mutex_unlock libc.pthread.PTHREAD_MUTEX_ERRORCHECK
// An errorcheck mutex reports EDEADLK on a second lock by the owner, EBUSY
// on trylock while held, and EPERM on unlock by a non-owner.
// ORACLE: any
// TIMEOUT: 20
#include <errno.h>
#include <pthread.h>

static pthread_mutex_t m;
static volatile int owner_locked;
static volatile int tester_done;

static void *owner(void *arg)
{
    (void)arg;
    if (pthread_mutex_lock(&m) != 0) return (void *)1L;
    owner_locked = 1;
    while (!tester_done)                    /* main releases us with tester_done */
        for (volatile int i = 0; i < 100; i++)
            ;
    if (pthread_mutex_unlock(&m) != 0) return (void *)2L;
    return 0;
}

int main(void)
{
    pthread_mutexattr_t attr;
    if (pthread_mutexattr_init(&attr) != 0) return 1;
    if (pthread_mutexattr_settype(&attr, PTHREAD_MUTEX_ERRORCHECK) != 0) return 2;
    if (pthread_mutex_init(&m, &attr) != 0) return 3;

    if (pthread_mutex_lock(&m) != 0) return 4;
    if (pthread_mutex_lock(&m) != EDEADLK) return 5;      /* self relock */
    if (pthread_mutex_trylock(&m) != EBUSY) return 6;     /* self trylock */
    if (pthread_mutex_unlock(&m) != 0) return 7;

    /* non-owner unlock must fail with EPERM while the owner holds it */
    pthread_t t;
    if (pthread_create(&t, 0, owner, 0) != 0) return 8;
    for (int i = 0; i < 20000000 && !owner_locked; i++)
        ;                                                 /* bounded wait for parking */
    if (!owner_locked) return 9;
    if (pthread_mutex_unlock(&m) != EPERM) return 10;     /* main is not the owner */
    tester_done = 1;
    void *r = 0;
    if (pthread_join(t, &r) != 0) return 11;
    if (r) return 12;
    if (pthread_mutex_destroy(&m) != 0) return 13;
    return 0;
}
