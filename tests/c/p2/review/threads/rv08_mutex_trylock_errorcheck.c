// FEATURES: libc.pthread.pthread_mutex_trylock libc.pthread.pthread_mutexattr_settype libc.pthread.pthread_mutex_init libc.pthread.pthread_mutex_lock libc.pthread.pthread_mutex_unlock
/* rv08 — pin test (passes on both c23cc and glibc): pthread_mutex_trylock on
 * a self-owned PTHREAD_MUTEX_ERRORCHECK mutex returns EBUSY.
 *
 * POSIX: trylock returns EBUSY whenever the mutex is already held — including
 * the ERRORCHECK type with the calling thread as owner; EDEADLK is reserved
 * for pthread_mutex_lock.  glibc 2.39 (Leader, gcc 13) returns 16 here, and
 * c23cc's mutex.c falls through to the plain CAS trylock and also reports
 * EBUSY.  An earlier draft of this test asserted EDEADLK (a review-claim
 * error); it was corrected on Leader's re-review.
 */
#include <stdio.h>

typedef unsigned long pthread_t;
typedef struct { int __i[10]; } pthread_mutex_t;
typedef struct { int __i; } pthread_mutexattr_t;
extern int pthread_mutex_init(pthread_mutex_t *, const pthread_mutexattr_t *);
extern int pthread_mutexattr_init(pthread_mutexattr_t *);
extern int pthread_mutexattr_settype(pthread_mutexattr_t *, int);
extern int pthread_mutex_lock(pthread_mutex_t *);
extern int pthread_mutex_trylock(pthread_mutex_t *);
extern int pthread_mutex_unlock(pthread_mutex_t *);

#define PTHREAD_MUTEX_ERRORCHECK 2
#define EBUSY 16

int main(void)
{
    pthread_mutex_t m;
    pthread_mutexattr_t a;

    if (pthread_mutexattr_init(&a) != 0)
        return 2;
    if (pthread_mutexattr_settype(&a, PTHREAD_MUTEX_ERRORCHECK) != 0)
        return 3;
    if (pthread_mutex_init(&m, &a) != 0)
        return 4;
    if (pthread_mutex_lock(&m) != 0)
        return 5;
    int r = pthread_mutex_trylock(&m);
    if (r != EBUSY) {
        printf("trylock on self-owned ERRORCHECK mutex returned %d, expected %d\n",
               r, EBUSY);
        return 1;
    }
    if (pthread_mutex_unlock(&m) != 0)
        return 6;
    return 0;
}
