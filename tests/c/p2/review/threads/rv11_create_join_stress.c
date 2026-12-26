// FEATURES: libc.pthread.pthread_create libc.pthread.pthread_join
/* rv11 — control test (expected to pass on both c23cc and glibc): 100
 * sequential pthread_create/pthread_join cycles.  Each thread returns a
 * distinct value through its start-routine return, and the joiner verifies
 * the retval plumbing plus stack map/munmap recycling across many threads.
 */
#include <stddef.h>

typedef unsigned long pthread_t;
extern int pthread_create(pthread_t *, const void *, void *(*)(void *), void *);
extern int pthread_join(pthread_t, void **);

static void *worker(void *arg)
{
    return arg;
}

int main(void)
{
    for (long i = 1; i <= 100; i++) {
        pthread_t t;
        void *res = 0;

        if (pthread_create(&t, 0, worker, (void *)i) != 0)
            return 2;
        if (pthread_join(t, &res) != 0)
            return 3;
        if (res != (void *)i)
            return 1;
    }
    return 0;
}
