#define _GNU_SOURCE 1
// FEATURES: libc.pthread.pthread_mutexattr_init libc.pthread.pthread_mutexattr_settype libc.pthread.pthread_mutexattr_gettype libc.pthread.pthread_mutexattr_destroy
// mutexattr round trip: settype then gettype returns the same kind for
// normal, recursive and errorcheck; destroy is callable.
// ORACLE: any
// TIMEOUT: 20
#include <pthread.h>

int main(void)
{
    pthread_mutexattr_t a;
    int t;

    if (pthread_mutexattr_init(&a) != 0) return 1;
    if (pthread_mutexattr_settype(&a, PTHREAD_MUTEX_NORMAL) != 0) return 2;
    if (pthread_mutexattr_gettype(&a, &t) != 0) return 3;
    if (t != PTHREAD_MUTEX_NORMAL) return 4;
    if (pthread_mutexattr_settype(&a, PTHREAD_MUTEX_RECURSIVE) != 0) return 5;
    if (pthread_mutexattr_gettype(&a, &t) != 0 || t != PTHREAD_MUTEX_RECURSIVE) return 6;
    if (pthread_mutexattr_settype(&a, PTHREAD_MUTEX_ERRORCHECK) != 0) return 7;
    if (pthread_mutexattr_gettype(&a, &t) != 0 || t != PTHREAD_MUTEX_ERRORCHECK) return 8;
    if (pthread_mutexattr_destroy(&a) != 0) return 9;

    /* a fresh attr object can be reused after destroy+init */
    if (pthread_mutexattr_init(&a) != 0) return 10;
    if (pthread_mutexattr_gettype(&a, &t) != 0) return 11;
    if (pthread_mutexattr_destroy(&a) != 0) return 12;
    return 0;
}
