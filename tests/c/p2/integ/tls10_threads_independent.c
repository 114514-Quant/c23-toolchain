// FEATURES: libc.pthread.pthread_create libc.pthread.pthread_join lang.thread.tls lang.thread.tls-init lang.prog.threads
// CFLAGS: -ftls-model=local-exec
// ORACLE: gcc
/* tls10 — integration: each thread gets its own copy of both an initialised
 * and an uninitialised file-scope _Thread_local object.  Workers increment
 * their private counter 1000 times and return it; the main thread's copies
 * must be untouched by the children's writes.
 * gcc 13 / glibc: every worker returns 1000, main still sees 42 / 0.
 */
#include <stdio.h>

typedef unsigned long pthread_t;
extern int pthread_create(pthread_t *, const void *, void *(*)(void *), void *);
extern int pthread_join(pthread_t, void **);

static _Thread_local int inited = 42;   /* .tdata */
static _Thread_local int counter;       /* .tbss  */
static volatile int go;

static void *worker(void *arg)
{
    (void)arg;
    while (!go)
        ;
    for (int k = 0; k < 1000; k++)
        counter++;
    return (void *)(long)counter;
}

int main(void)
{
    pthread_t t[4];
    void *res;

    for (int k = 0; k < 4; k++)
        if (pthread_create(&t[k], 0, worker, 0) != 0)
            return 2;
    go = 1;
    for (int k = 0; k < 4; k++) {
        if (pthread_join(t[k], &res) != 0)
            return 3;
        if ((long)res != 1000) {
            printf("worker %d saw %ld\n", k, (long)res);
            return 1;
        }
    }
    if (inited != 42 || counter != 0) {
        printf("main saw child writes: inited=%d counter=%d\n", inited, counter);
        return 4;
    }
    printf("ok\n");
    return 0;
}
