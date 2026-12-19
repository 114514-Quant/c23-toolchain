// FEATURES: libc.pthread.pthread_rwlock_init libc.pthread.pthread_rwlock_wrlock libc.pthread.pthread_rwlock_rdlock libc.pthread.pthread_rwlock_unlock
/* rv09 — PH2-PTHREAD-SYNC: pthread_rwlock_rdlock deadlocks when the calling
 * thread already holds the write lock.
 *
 * glibc tracks the write owner (__cur_writer == THREAD_SELF) and returns
 * EDEADLK (35) from pthread_rwlock_rdlock in that case.  c23cc's rwlock.c
 * (libc/src/thread/sync/rwlock.c) only checks the reader/writer counters, so
 * the recursive rdlock blocks on the writer it holds itself and the test
 * times out.
 */
// TIMEOUT: 5
#include <stdio.h>

typedef struct { int __i[14]; } pthread_rwlock_t;
extern int pthread_rwlock_init(pthread_rwlock_t *, const void *);
extern int pthread_rwlock_wrlock(pthread_rwlock_t *);
extern int pthread_rwlock_rdlock(pthread_rwlock_t *);
extern int pthread_rwlock_unlock(pthread_rwlock_t *);

#define EDEADLK 35

int main(void)
{
    pthread_rwlock_t rw;

    if (pthread_rwlock_init(&rw, 0) != 0)
        return 2;
    if (pthread_rwlock_wrlock(&rw) != 0)
        return 3;
    int r = pthread_rwlock_rdlock(&rw);
    if (r != EDEADLK) {
        printf("rdlock while holding wrlock returned %d, expected %d\n", r, EDEADLK);
        return 1;
    }
    if (pthread_rwlock_unlock(&rw) != 0)
        return 4;
    return 0;
}
