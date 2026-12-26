// FEATURES: lang.decl.thread-local lang.thread.tls lang.thread.tls-init libc.pthread.pthread_create libc.pthread.pthread_join lang.prog.threads
// CFLAGS: -ftls-model=local-exec
// ORACLE: gcc
/* tls11 — integration: a block-scope `static _Thread_local` object is real
 * TLS (one instance per thread), not a shared static.  Each worker calls the
 * function twice and returns the second value; main checks its own instance.
 * gcc 13 / glibc: workers return 5, main prints 5.
 */
#include <stdio.h>

typedef unsigned long pthread_t;
extern int pthread_create(pthread_t *, const void *, void *(*)(void *), void *);
extern int pthread_join(pthread_t, void **);

static int bump(void)
{
    static _Thread_local int s = 3;      /* block-scope static TLS */
    s++;
    return s;
}

static volatile int go;

static void *worker(void *arg)
{
    (void)arg;
    while (!go)
        ;
    bump();                              /* 4, discarded */
    return (void *)(long)bump();         /* 5 */
}

int main(void)
{
    pthread_t t[2];
    void *res;

    if (bump() != 4)                     /* main's own instance */
        return 1;
    for (int k = 0; k < 2; k++)
        if (pthread_create(&t[k], 0, worker, 0) != 0)
            return 2;
    go = 1;
    for (int k = 0; k < 2; k++) {
        if (pthread_join(t[k], &res) != 0)
            return 3;
        if ((long)res != 5) {
            printf("worker %d returned %ld\n", k, (long)res);
            return 4;
        }
    }
    printf("%d\n", bump());              /* main's instance again: 5 */
    return 0;
}
