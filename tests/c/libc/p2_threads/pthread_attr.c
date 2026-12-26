// FEATURES: libc.pthread.pthread_create libc.pthread.pthread_join libc.pthread.pthread_attr_init libc.pthread.pthread_attr_destroy libc.pthread.pthread_attr_setdetachstate libc.pthread.pthread_attr_getdetachstate libc.pthread.pthread_attr_setstacksize libc.pthread.pthread_attr_getstacksize
// pthread_attr_t round trips and creating a thread with an explicit JOINABLE
// attr object.
// ORACLE: any
// TIMEOUT: 20
#include <pthread.h>

static void *start(void *arg)
{
    (void)arg;
    return 0;
}

int main(void)
{
    pthread_attr_t a;
    int st = -1;
    size_t ss = 0;

    if (pthread_attr_init(&a) != 0) return 1;
    if (pthread_attr_getdetachstate(&a, &st) != 0 || st != PTHREAD_CREATE_JOINABLE) return 2;
    if (pthread_attr_setdetachstate(&a, PTHREAD_CREATE_JOINABLE) != 0) return 3;
    if (pthread_attr_setdetachstate(&a, PTHREAD_CREATE_DETACHED) != 0) return 4;
    if (pthread_attr_getdetachstate(&a, &st) != 0 || st != PTHREAD_CREATE_DETACHED) return 5;
    if (pthread_attr_setstacksize(&a, 65536) != 0) return 6;
    if (pthread_attr_getstacksize(&a, &ss) != 0 || ss != 65536) return 7;
    if (pthread_attr_destroy(&a) != 0) return 8;

    /* a thread created with an explicit joinable attr object is joinable */
    pthread_attr_t b;
    pthread_t t;
    if (pthread_attr_init(&b) != 0) return 9;
    if (pthread_attr_setdetachstate(&b, PTHREAD_CREATE_JOINABLE) != 0) return 10;
    if (pthread_create(&t, &b, start, 0) != 0) return 11;
    if (pthread_attr_destroy(&b) != 0) return 12;
    if (pthread_join(t, 0) != 0) return 13;
    return 0;
}
