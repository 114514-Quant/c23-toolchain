// FEATURES: libc.pthread.pthread_mutexattr_settype libc.pthread.pthread_mutexattr_gettype libc.pthread.pthread_mutex_lock libc.pthread.pthread_mutex_trylock libc.pthread.pthread_mutex_unlock libc.pthread.PTHREAD_MUTEX_ERRORCHECK
// An error-checking mutex reports EDEADLK on a self relock and EPERM on an
// unlock by a thread that does not own it.
// ORACLE: any
// TIMEOUT: 20
#define _GNU_SOURCE
#include <errno.h>
#include <pthread.h>

int main(void)
{
    pthread_mutexattr_t ma;
    pthread_mutex_t m;
    int ty = -1;

    if (pthread_mutexattr_init(&ma) != 0) return 1;
    if (pthread_mutexattr_settype(&ma, PTHREAD_MUTEX_ERRORCHECK) != 0) return 2;
    if (pthread_mutexattr_gettype(&ma, &ty) != 0 || ty != PTHREAD_MUTEX_ERRORCHECK) return 3;
    if (pthread_mutex_init(&m, &ma) != 0) return 4;

    if (pthread_mutex_lock(&m) != 0) return 5;
    if (pthread_mutex_lock(&m) != EDEADLK) return 6;    /* self relock detected */
    if (pthread_mutex_trylock(&m) != EBUSY) return 7;   /* still held by self */
    if (pthread_mutex_unlock(&m) != 0) return 8;
    if (pthread_mutex_unlock(&m) != EPERM) return 9;    /* no longer owned */
    if (pthread_mutex_lock(&m) != 0) return 10;
    if (pthread_mutex_unlock(&m) != 0) return 11;
    if (pthread_mutex_destroy(&m) != 0) return 12;
    if (pthread_mutexattr_destroy(&ma) != 0) return 13;
    return 0;
}
